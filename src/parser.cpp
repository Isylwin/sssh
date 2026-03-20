#include "parser.h"
#include "lexer.h"
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <iostream>

BuiltinType str_to_builtin(std::string value) {
    if(value == "exit") {
        return BuiltinType::Exit;
    } else if(value == "type") {
        return BuiltinType::Type;
    } else if(value == "pwd") {
        return BuiltinType::Pwd;
    } else if(value == "echo") {
        return BuiltinType::Echo;
    } else if(value == "cd") {
        return BuiltinType::Cd;
    } else if(value == "history") {
        return BuiltinType::History;
    }

    return BuiltinType::Exec;
}

constexpr const char* builtin_to_string(BuiltinType e)
{
    switch (e)
    {
        case BuiltinType::Exit: return "EXIT";
        case BuiltinType::Exec: return "EXEC";
        case BuiltinType::Type: return "TYPE";
        case BuiltinType::Echo: return "ECHO";
        case BuiltinType::Pwd: return "PWD";
        case BuiltinType::Cd: return "CD";
        case BuiltinType::History: return "HISTORY";
    }
}

constexpr const char* redirect_type_to_string(RedirectType e)
{
    switch (e)
    {
        case RedirectType::WriteStdOut: return ">";
        case RedirectType::WriteStdErr: return "2>";
        case RedirectType::WriteStdOutAndErr: return "&>";
        case RedirectType::AppendOut: return ">>";
        case RedirectType::AppendErr: return "2>>";
    }
}

void Argument::accept(NodeVisitor& visitor) {
    visitor.visit(*this);
}

void Executable::accept(NodeVisitor& visitor) {
    visitor.visit(*this);
}

void Redirection::accept(NodeVisitor& visitor) {
    visitor.visit(*this);
}

void Pipe::accept(NodeVisitor& visitor) {
    visitor.visit(*this);
}

bool Executable::can_fork() const {
    switch (type) {
    case BuiltinType::Exit:
    case BuiltinType::Cd:
    case BuiltinType::History:
        return false;
    default:
        return true;
    }
}

void PrintVisitor::visit(Argument& node) {
    os << "Argument(" << node.value << ")";
}

void PrintVisitor::visit(Executable& node) {
    os << "Executable(" << builtin_to_string(node.type) << ", " << node.name << ", [";
    for (const auto& arg : node.arguments) {
        os << *arg << ", ";
    }
    os << "])";
}

void PrintVisitor::visit(Redirection& node) {
    os << "Redirection(" << node.filename << ", " << redirect_type_to_string(node.type) << ", " << *node.executable << ")";
}

void PrintVisitor::visit(Pipe& node) {
    os << "Pipe(" << *node.left << ", " << *node.right << ")";
}

std::ostream& operator<<(std::ostream& os, const Node& node) {
    PrintVisitor visitor(os);
    const_cast<Node&>(node).accept(visitor);
    return os;
}

std::unique_ptr<Node> Parser::parse() {
    this->index = -1;
    std::unique_ptr<Node> result;

    auto curr = advance();
    while(curr.id != TokenId::Invalid) {
        if(curr.id == TokenId::Whitespace) {
            curr = advance();
            continue;
        }
        if(curr.id == TokenId::Text || curr.id == TokenId::DoubleQuote || curr.id == TokenId::Quote) {
            result = parse_executable(curr);
        } else if (curr.id == TokenId::RedirectOut || curr.id == TokenId::RedirectErr || curr.id == TokenId::AppendOut || curr.id == TokenId::AppendErr) {
            result = parse_redirection(curr, std::move(result));
        } else if (curr.id == TokenId::Pipe) {
            result = parse_pipe(curr, std::move(result));
        } else {
            throw std::invalid_argument(std::string("Unexpected token: ") + token_id_to_string(curr.id));
        }
        curr = advance();
    }

    return result;
}

Token Parser::current() const {
    if (this->index >= this->input.size()) {
        return Token(TokenId::Invalid, std::string());
    }
    return this->input[this->index];
}

Token Parser::advance() {
    if (this->index + 1 >= this->input.size())
        return Token(TokenId::Invalid, std::string());
    this->index++;
    return this->input[this->index];
}

Token Parser::peek() const {
    if (this->index + 1 >= this->input.size())
        return Token(TokenId::Invalid, std::string());
    return this->input[this->index + 1];
}

void Parser::advance_while(auto predicate) {
    advance_while(predicate, [](Token x){});
}

void Parser::advance_while(auto predicate, auto action) {
    auto next = peek();
    while(next.id != TokenId::Invalid && predicate(next)) {
        auto curr = advance();
        action(curr);
        next = peek();        
    }
}


std::unique_ptr<Node> Parser::parse_executable(Token curr) {
    auto value = parse_text(curr);
    if (value.empty()) {
        return nullptr;
    }

    auto type = str_to_builtin(value);
    auto args = std::vector<std::unique_ptr<Argument>>();

    while (true) {
        if(peek().id == TokenId::Whitespace) {
            advance();
        }
        if(peek().id == TokenId::Text || peek().id == TokenId::DoubleQuote || peek().id == TokenId::Quote) {
            auto arg_token = advance();
            auto arg_value = parse_text(arg_token);
            if (!arg_value.empty()) {
                args.push_back(std::make_unique<Argument>(arg_value));
            }
        } else {
            break;
        }
    }
    
    return std::make_unique<Executable>(type, value, std::move(args));
}

std::string Parser::parse_text(const Token &curr) {
    if (curr.id != TokenId::Text && curr.id != TokenId::Quote && curr.id != TokenId::DoubleQuote) {
        throw std::invalid_argument("Expected text token");
    }
    std::stringstream s;
    s << curr.value;
    auto predicate = [](Token t) { return t.id == TokenId::Text || t.id == TokenId::Quote || t.id == TokenId::DoubleQuote; };
    auto action = [&s](Token t) { s << t.value; };
    advance_while(predicate, action);
    return s.str();
}

std::unique_ptr<Node> Parser::parse_redirection(Token curr, std::unique_ptr<Node> src) {
    advance_while([](Token t) { return t.id == TokenId::Whitespace; });
    auto next = advance();

    RedirectType type;
    if (curr.id == TokenId::RedirectOut) {
        type = RedirectType::WriteStdOut;
    } else if (curr.id == TokenId::RedirectErr) {
        type = RedirectType::WriteStdErr;
    } else if (curr.id == TokenId::AppendOut) {
        type = RedirectType::AppendOut;
    } else if (curr.id == TokenId::AppendErr) {
        type = RedirectType::AppendErr;
    } else {
        throw std::invalid_argument("Invalid TokenID for direct operation");
    }
    return std::make_unique<Redirection>(std::move(src), parse_text(next), type);
}

std::unique_ptr<Node> Parser::parse_pipe(Token curr, std::unique_ptr<Node> src) {
    advance_while([](Token t) { return t.id == TokenId::Whitespace; });
    auto next = advance();
    return std::make_unique<Pipe>(std::move(src), parse_executable(next));
}