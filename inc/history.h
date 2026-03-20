# pragma once

#include <string>

namespace shell {
    void initialize_history();
    void exit_history();
    void add_history(std::string &line);
    void read_history(std::string &filename);
    void write_history(std::string &filename);
    void append_history(std::string &filename);
    void print_history(std::ostream &os, int num_entries = -1);
}


