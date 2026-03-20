#include "readline/history.h"

#include "history.h"
#include <iostream>
#include <ostream>

namespace shell {
    auto static prev = 0;

    void initialize_history() {
        using_history();
        auto path = std::getenv("HISTFILE");
        if (path != nullptr) {
            auto filename = std::string(path);
            shell::read_history(filename);
            auto state = history_get_history_state();
            prev = state->length;
        }
    }

    void exit_history() {
        auto path = std::getenv("HISTFILE");
        if (path != nullptr) {
            auto filename = std::string(path);
            shell::append_history(filename);
        }
    }

    void add_history(std::string &line) {
        ::add_history(line.c_str());
    }

    void read_history(std::string &filename) {
        ::read_history(filename.c_str());
    }

    void write_history(std::string &filename) {
        ::write_history(filename.c_str());
    }

    void append_history(std::string &filename) {
        auto state = history_get_history_state();
        ::append_history(state->length - prev, filename.c_str());
        prev = state->length;
    }

    void print_history(std::ostream &os, int num_entries) {
        auto history = history_list();
        auto state = history_get_history_state();
        auto start_index = 0;

        if (num_entries >= 0) {
            start_index = std::max(state->length - num_entries, 0);
        }

        if (history != nullptr) {
            for (int i = start_index; history[i] != nullptr; i++) {
                auto hr_index = i + 1; // Make sure we start at 1 for human readability
                os << "    " << hr_index << "  " << history[i]->line << std::endl;
            }
        }
    }
}