#include <string>
#include <vector>

#include "parser.h"

class Arguments {
    
    public:
        Arguments(std::vector<std::string> arguments) : arguments(arguments) {};
        Arguments() {};
        
        size_t size() const { return this->arguments.size(); };
        std::string as_string() const;

        std::vector<std::string> arguments;
};

class Command {
    protected:
        std::string name;
        Arguments args;

    public:
        Command(std::string name, Arguments args) : name(name), args(args) {};
        Command(std::string name) : name(name), args(Arguments()) {};
        virtual ~Command() = default;
        virtual int execute() = 0;
};

class ExitCommand : public Command {
    public:
        ExitCommand() : Command{"exit"} {};
        int execute() override;
};

class TypeCommand : public Command {
    public:
        TypeCommand(Arguments args) : Command{"type", args} {};
        int execute() override;
};

class EchoCommand : public Command {
    public:
        EchoCommand(Arguments args) : Command{"echo", args} {};
        int execute() override;
};

class PwdCommand : public Command {
    public:
        PwdCommand() : Command{"pwd"} {};
        int execute() override;
};

class CdCommand : public Command {
    public:
        CdCommand(Arguments args) : Command{"cd", args} {};
        int execute() override;
};

class ExecCommand : public Command {
    public:
        ExecCommand(std::string name, Arguments args) : Command{name, args} {};
        int execute() override;
};

class HistoryCommand : public Command {
    public:
        HistoryCommand(Arguments args) : Command{"history", args} {};
        int execute() override;
};

class CommandVisitor : public NodeVisitor {
    public:
        CommandVisitor(Parser parser) : parser(parser) {};
        
        void execute();
        
        void visit(Argument& node) override;
        void visit(Executable& node) override;
        void visit(Redirection& node) override;
        void visit(Pipe& node) override;
        
    private:
        Parser parser;
};

class ChildExecutor : public NodeVisitor {
    public:
        void visit(Argument& node) override;
        void visit(Executable& node) override;
        void visit(Redirection& node) override;
        void visit(Pipe& node) override;
};