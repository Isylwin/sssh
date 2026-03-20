#include "command.h"
#include "history.h"
#include "parser.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <memory>
#include <ostream>
#include <sstream>
#include <optional>
#include <vector>
#include <utility>

#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include "defines.h"

namespace fs = std::filesystem;

struct FileDescriptor {
    int fd = -1;

    explicit FileDescriptor(int fd) : fd(fd) {}
    ~FileDescriptor() { if (fd != -1) close(fd); }

    // non-copyable, movable
    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;
    FileDescriptor(FileDescriptor&& o) : fd(std::exchange(o.fd, -1)) {}

    int get() const { return fd; }
    bool valid() const { return fd != -1; }
};

FileDescriptor open_for_redirect(const Redirection& n) {
    int flags = O_WRONLY | O_CREAT | (n.type == RedirectType::AppendErr || n.type == RedirectType::AppendOut ? O_APPEND : O_TRUNC);
    return FileDescriptor(open(n.filename.c_str(), flags, 0644));
}

/** joins a vector of strings into a single string */
std::string string_join(const std::vector<std::string> &strs, const std::string delim)
{
    if (strs.size() == 0) return "";
    std::vector<char> res;
    for (int i = 0; i < strs.size()-1; ++i)
    {
        for (auto c: strs[i]) res.push_back(c);
        for (auto c: delim) res.push_back(c);
    }
    for (auto c: strs[strs.size()-1]) res.push_back(c);
    return std::string{res.begin(), res.end()};
}

std::optional<std::string> find_executable(const std::string &name) {
    auto path = std::getenv("PATH");
    if (path != nullptr) {
      std::stringstream path_stream(path);
      std::string dir;
      while(std::getline(path_stream, dir, os_pathsep)) {
        std::string path_name = dir + os_sep + name;
        // access returns a 0 on success
        if (! access (path_name.c_str(), X_OK)) {
          return std::make_optional(path_name);
        }
      }
    }
    return std::nullopt;
}

std::string Arguments::as_string() const {
    return string_join(this->arguments, " ");
}

int ExitCommand::execute() {
    //TODO Maybe dont just exit
    shell::exit_history();
    exit(EXIT_SUCCESS);
}

int EchoCommand::execute() {
    std::cout << this->args.as_string() << std::endl;
    return 1;
}

int TypeCommand::execute() {
    auto argument = this->args.as_string();
    if (c_builtins.end() != std::find(c_builtins.begin(), c_builtins.end(), argument)) {
        std::cout << argument << " is a shell builtin" << std::endl;
    } else if (auto full_path = find_executable(argument); full_path.has_value()) {
        std::cout << argument << " is " << full_path.value() << std::endl;
    } else {
        std::cout << argument << ": not found" << std::endl;
    }
    return 1;
}

int PwdCommand::execute() {
    std::cout << fs::current_path().string() << std::endl;
    return 1;
}

int CdCommand::execute() {
    auto path = fs::path();
    auto arguments = this->args.as_string();

    if (arguments.contains('~')) {
        auto home_dir = std::getenv("HOME");
        const auto pos{arguments.find('~')};
        
        const auto before{arguments.substr(0,pos)};
        const auto after{arguments.substr(pos+1)};
        path += (before + home_dir + after);
    } else {
        path += arguments;
    }

    auto ec = std::error_code();
    fs::current_path(path, ec);
    if (ec.value()) {
        std::cout << this->name << ": " << arguments << ": No such file or directory" << std::endl;
    }
    return 1;
}

int HistoryCommand::execute() {
    auto recent_number = -1;

    if (this->args.size() > 0) {
        auto argument = this->args.arguments[0];
        // If -r is provided as an argument, we read the history from the history file before printing it.
        if (argument == "-r") {
            //TODO check for argument size and maybe print error if no filename provided
            shell::read_history(this->args.arguments[1]);
            return 1;
        } else if (argument == "-w") {
            //TODO check for argument size and maybe print error if no filename provided
            shell::write_history(this->args.arguments[1]);
            return 1;
        } else if (argument == "-a") {
            //TODO check for argument size and maybe print error if no filename provided
            shell::append_history(this->args.arguments[1]);
            return 1;
        } else {
            // If an argument is provided, we try to parse it as a number and use it to determine how many recent history entries to show.
            try {
                recent_number = std::stoi(this->args.arguments[0]);
            } catch (const std::exception& e) {
                std::cout << this->args.arguments[0] << ": history: numeric argument required" << std::endl;
                return 1;
            }
        }
    }

    shell::print_history(std::cout, recent_number);
    return 1;
}

int ExecCommand::execute() {
    auto command = this->name;
    auto parameters = this->args;

    if (auto full_path = find_executable(command); full_path.has_value()) {
        auto program_args = std::vector<std::string>{command}; 
        program_args.insert(program_args.end(), parameters.arguments.begin(), parameters.arguments.end());  //Also add program name to args
        
        std::vector<char*> c_args;
        c_args.reserve(program_args.size() + 1);

        std::transform(program_args.begin(), program_args.end(),
                      std::back_inserter(c_args),
                      [](std::string& s) { return s.data(); });

        c_args.push_back(nullptr);

        execv(full_path.value().c_str(), c_args.data());
    } else {
        std::cout << command << ": command not found" << std::endl;
        return 1;
    }
    return 0;
}

Arguments to_arguments(const std::vector<std::unique_ptr<Argument>>& argument_nodes) {
    std::vector<std::string> args;
    for (const auto& arg_node : argument_nodes) {
        args.push_back(arg_node->value);
    }
    return Arguments(args);
}

std::unique_ptr<Command> build_command(Executable& executable) {
    switch (executable.type) {
        case BuiltinType::Exit:
            return std::make_unique<ExitCommand>();
        case BuiltinType::Exec:
            return std::make_unique<ExecCommand>(executable.name, to_arguments(executable.arguments));
        case BuiltinType::Echo:
            return std::make_unique<EchoCommand>(to_arguments(executable.arguments));
        case BuiltinType::Type:
            return std::make_unique<TypeCommand>(to_arguments(executable.arguments));
        case BuiltinType::Pwd:
            return std::make_unique<PwdCommand>();
        case BuiltinType::Cd:
            return std::make_unique<CdCommand>(to_arguments(executable.arguments));
        case BuiltinType::History:
            return std::make_unique<HistoryCommand>(to_arguments(executable.arguments));
    }
}

void fork_and_execute(Node& node) {
    pid_t pid = fork();
    if (pid == 0) {
        ChildExecutor executor;
        node.accept(executor);
        std::exit(1);
    }
    waitpid(pid, nullptr, 0);
}

void dup_and_execute(NodeVisitor& me, Node& node, int pipe_close_fd, int pipe_dup_fd, int dup_fd) {
    //TODO Doesnt take stderr into account at all
    close(pipe_close_fd);
    dup2(pipe_dup_fd, dup_fd);
    close(pipe_dup_fd);
    node.accept(me);
}

void CommandVisitor::visit(Argument& node) {}

void CommandVisitor::visit(Executable& node) {
    if (!node.can_fork()) {
        ChildExecutor executor;
        node.accept(executor);
        return;
    }

    fork_and_execute(node);
}

void CommandVisitor::visit(Redirection& node) {
    // Special case for non-forkable builtins
    if (!node.executable->can_fork()) {
        auto fd = open_for_redirect(node);
        // Special builtins only print to stdout, so we can just redirect that
        int saved = dup(STDOUT_FILENO);
        dup2(fd.get(), STDOUT_FILENO);
        node.executable->accept(*this);
        dup2(saved, STDOUT_FILENO);
        close(saved);
        return;
    }

    fork_and_execute(node);
}

void CommandVisitor::visit(Pipe& node) {
    int pipe_fds[2];
    if (pipe2(pipe_fds, O_CLOEXEC) == -1) {
        //TODO maybe not exit
        std::cerr << "Failed to create pipe" << std::endl;
        return;
    }

    // Special case for non-forkable builtins on the left side of the pipe. 
    // We execute the left side in the parent process and redirect its output to the pipe, 
    // then execute the right side in a child process with its input coming from the pipe.
    if (!node.left->can_fork()) {
        pid_t pid = fork();

        if (pid == -1) {
            std::cerr << "Failed to fork process for pipe" << std::endl;
            return;
        } else if (pid == 0) {
            //Child
            dup_and_execute(*this, *node.right, pipe_fds[1], pipe_fds[0], STDIN_FILENO);
            std::exit(1);
        } else {
            int saved = dup(STDOUT_FILENO);
            dup_and_execute(*this, *node.left, pipe_fds[0], pipe_fds[1], STDOUT_FILENO);
            dup2(saved, STDOUT_FILENO);
            close(saved);
            waitpid(pid, nullptr, 0);
        }
    } else {
        fork_and_execute(node);
    }
}

void CommandVisitor::execute() {
    auto parse_result = this->parser.parse();
    parse_result->accept(*this);
}

void ChildExecutor::visit(Argument& node) {
    // noop
}

void ChildExecutor::visit(Executable& node) {
    build_command(node)->execute();
}

void ChildExecutor::visit(Redirection& node) {
    auto fd = open_for_redirect(node);
    if (!fd.valid()) {
        std::cerr << "Failed to open file for redirection: " << node.filename << std::endl;
        return;
    }

    switch (node.type) {
        case RedirectType::WriteStdOut:
        case RedirectType::AppendOut:   dup2(fd.get(), STDOUT_FILENO); break;
        case RedirectType::WriteStdErr:
        case RedirectType::AppendErr:   dup2(fd.get(), STDERR_FILENO); break;
        case RedirectType::WriteStdOutAndErr:
            dup2(fd.get(), STDOUT_FILENO);
            dup2(fd.get(), STDERR_FILENO);
            break;
    }

    node.executable->accept(*this);
}

void ChildExecutor::visit(Pipe& node) {
    int pipe_fds[2];
    if (pipe2(pipe_fds, O_CLOEXEC) == -1) {
        //TODO maybe not exit
        std::cerr << "Failed to create pipe" << std::endl;
        return;
    }

    pid_t pid = fork();
    if (pid == -1) {
        std::cerr << "Failed to fork process for pipe" << std::endl;
        return;
    } else if (pid == 0) {
        dup_and_execute(*this, *node.left, pipe_fds[0], pipe_fds[1], STDOUT_FILENO);
        std::exit(1);
    } else {
        dup_and_execute(*this, *node.right, pipe_fds[1], pipe_fds[0], STDIN_FILENO);
        waitpid(pid, nullptr, 0); // Wait for child to finish
    }
}
