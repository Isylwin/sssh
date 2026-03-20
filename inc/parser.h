#pragma once

#include <array>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "lexer.h"

enum class BuiltinType {
    Exit,
    Exec,
    Echo,
    Type,
    Pwd,
    Cd,
    History,
};

constexpr std::array c_builtins = { "echo", "exit", "type", "pwd", "cd", "history" };

class NodeVisitor;

struct Node {
    virtual ~Node() = default;
    virtual void accept(NodeVisitor& visitor) = 0;
    virtual bool can_fork() const { return true; }
    friend std::ostream& operator<<(std::ostream& os, const Node& node);
};

struct Argument : public Node {
    std::string value;
    Argument(std::string value): value(value) {};
    void accept(NodeVisitor& visitor) override;
};

struct Executable : public Node {
    BuiltinType type;
    std::string name;
    std::vector<std::unique_ptr<Argument>> arguments;

    Executable(BuiltinType type, std::string name, std::vector<std::unique_ptr<Argument>> arguments)
        : type(type), name(name), arguments(std::move(arguments)) {};
    
    Executable(const Executable&) = delete;
    Executable& operator=(const Executable&) = delete;
    
    Executable(Executable&&) = default;
    Executable& operator=(Executable&&) = default;
    
    void accept(NodeVisitor& visitor) override;
    bool can_fork() const override;
};

// We could do smart things with bits here but this is good enough for now
enum class RedirectType {
    WriteStdOut,        // 1> >
    WriteStdErr,        // 2>
    WriteStdOutAndErr,  // &>
    AppendOut,          // 1>> >> 
    AppendErr           // 2>>
};

struct Redirection : Node {
    std::unique_ptr<Node> executable;
    std::string filename;
    RedirectType type;
    Redirection(std::unique_ptr<Node> executable, std::string filename, RedirectType type): executable(std::move(executable)), filename(filename), type(type) {};
    void accept(NodeVisitor& visitor) override;
};

struct Pipe : Node {
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
    Pipe(std::unique_ptr<Node> left, std::unique_ptr<Node> right): left(std::move(left)), right(std::move(right)) {};
    void accept(NodeVisitor& visitor) override;
};

class NodeVisitor {
public:
    virtual ~NodeVisitor() = default;
    virtual void visit(Argument& node) = 0;
    virtual void visit(Executable& node) = 0;
    virtual void visit(Redirection& node) = 0;
    virtual void visit(Pipe& node) = 0;
};

class PrintVisitor : public NodeVisitor {
private:
    std::ostream& os;

public:
    PrintVisitor(std::ostream& os) : os(os) {}
    
    void visit(Argument& node) override;
    void visit(Executable& node) override;
    void visit(Redirection& node) override;
    void visit(Pipe& node) override;
};

class Parser {
    public:
    Parser(Lexer lexer): input(lexer.lex()), index(-1) {};
    
    std::unique_ptr<Node> parse();
    
    private:
        std::vector<Token> input;
        size_t index;

        Token current() const;
        Token advance();
        Token peek() const;

        void advance_while(auto predicate);        
        void advance_while(auto predicate, auto action);

        std::string parse_text(const Token &curr);
        
        std::unique_ptr<Node> parse_executable(Token curr);
        std::unique_ptr<Node> parse_redirection(Token curr, std::unique_ptr<Node> left);
        std::unique_ptr<Node> parse_pipe(Token curr, std::unique_ptr<Node> left);
};
