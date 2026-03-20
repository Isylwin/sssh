#include "lexer.h"
#include <cctype>
#include <sstream>
#include <iostream>


std::ostream &operator<<(std::ostream &os, const Token &p)
{
    return os << "(" << token_id_to_string(p.id) << "," << p.value << ")";
}

std::vector<Token> Lexer::lex() {
    this->index = -1;
    std::vector<Token> result;
    while(char curr = advance()) {
        Token token; // Hope for compiler optimization
        auto next = peek();
        if (curr == '\'') {
            token = this->parse_quote(curr);
        } else if (curr == '"') {
            token = this->parse_d_quote(curr);
        } else if (curr == '\\') {
            curr = advance();
            token = this->parse_text(curr);
        } else if (curr == '|') {
            token = Token(TokenId::Pipe, "|");
        } else if (curr == '>' || curr == '1' || curr == '2') {
            token = parse_redirect(curr);
        } else if (std::isspace(curr)) {
            token = this->parse_space(curr);
        } else {
            token = this->parse_text(curr);
        }
        result.push_back(token);
    }
    return result;
}

char Lexer::advance() {
    if (this->index + 1 >= this->input.length())
        return '\0';
    this->index++;
    return this->input[this->index];
}

char Lexer::peek() const {
    return peek(1);
}

char Lexer::peek(size_t offset) const {
    if (this->index + offset >= this->input.length())
        return '\0';
    return this->input[this->index + offset];
}

Token Lexer::parse_space(char curr) {
    std::stringstream s;
    s << curr;
    char next;
    while((next = peek())) {
        if (std::isspace(next)) {
            curr = advance();
            s << curr;
        } else {
            break;
        }
    }
    return Token(TokenId::Whitespace, s.str());
}

Token Lexer::parse_text(char curr) {
    std::stringstream s;
    s << curr;
    while(char next = peek()) {
        if (std::isalnum(next) || next == '-' || next == '_') {
            curr = advance();
            s << curr;
        } else if (next == '\\') {
            curr = advance();
            curr = advance();
            s << curr;
        } else {
            break;
        }
    }
    return Token(TokenId::Text, s.str());
}

Token Lexer::parse_quote(char curr) {
    std::stringstream s;
    while((curr = advance())) {
        if (curr == '\0')
            break;

        if (curr == '\'') {
            return Token(TokenId::Quote, s.str());
        }
        s << curr;
    }
    return Token(TokenId::Invalid, s.str());
}

Token Lexer::parse_d_quote(char curr) {
    std::stringstream s;
    while((curr = advance())) {
        if (curr == '\0')
            break;

        if (curr == '\\') {
            auto next = peek();
            if (next == '"' || next == '\\' || next == '$' || next == '`' || next == '\n') {
                curr = advance();
            }
        } else if (curr == '"') {
            return Token(TokenId::DoubleQuote, s.str());
        }
        s << curr;
    }
    return Token(TokenId::Invalid, s.str());
}

Token Lexer::parse_redirect(char curr) {
    auto next = peek();
    auto next_next = peek(2);

    if (curr == '1') {
        if (next == '>' and next_next == '>') {
            advance();
            advance();
            return Token(TokenId::AppendOut, "");
        } else if (next == '>') {
            advance();
            return Token(TokenId::RedirectOut, "");
        } else {
            return parse_text(curr);
        }
    } else if (curr == '2') {
        if (next == '>' and next_next == '>') {
            advance();
            advance();
            return Token(TokenId::AppendErr, "");
        } else if (next == '>') {
            advance();
            return Token(TokenId::RedirectErr, "");
        } else {
            return parse_text(curr);
        }
    } else if (curr == '>') {
        if (next == '>') {
            advance();
            return Token(TokenId::AppendOut, "");
        } else {
            return Token(TokenId::RedirectOut, "");
        }
    } else {
        throw std::invalid_argument(std::string("Unexpected redirect token: ") + curr + next);
    }
}