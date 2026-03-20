#pragma once

#include <string>
#include <vector>

enum class TokenId {
    Invalid,
    Whitespace,
    Text,
    Quote,
    DoubleQuote,
    RedirectOut,
    RedirectErr,
    AppendOut,
    AppendErr,
    Pipe,
};

constexpr const char* token_id_to_string(const TokenId &e) {
    switch (e)
    {
        case TokenId::Invalid: return "INVALID";
        case TokenId::Quote: return "QUOTE";
        case TokenId::DoubleQuote: return "DOUBLE_QUOTE";
        case TokenId::Whitespace: return "WHITESPACE";
        case TokenId::Text: return "TEXT";
        case TokenId::RedirectOut: return "REDIRECT_OUT";
        case TokenId::RedirectErr: return "REDIRECT_ERR";
        case TokenId::AppendOut: return "APPEND_OUT";
        case TokenId::AppendErr: return "APPEND_ERR";
        case TokenId::Pipe: return "PIPE";
    }
}

struct Token {
    TokenId id;
    std::string value;

    Token() {};
    Token(TokenId id, std::string value) : id(id), value(value) {};

    friend std::ostream& operator<<(std::ostream& os, const Token& p);
};

class Lexer {
    public:
        Lexer(std::string input) : input(input), index(-1) {};
        std::vector<Token> lex();
    
    private:
        std::string input;
        size_t index;

        char advance();
        char peek() const;
        char peek(size_t offset) const;

        Token parse_text(char curr);
        Token parse_space(char curr);
        Token parse_quote(char curr);
        Token parse_d_quote(char curr);
        Token parse_redirect(char curr);
};
