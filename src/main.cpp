#include <iostream>
#include <string>
#include <sstream>
#include <filesystem>

#include "readline/readline.h"

#include "lexer.h"
#include "parser.h"
#include "command.h"
#include "defines.h"
#include "history.h"

namespace fs = std::filesystem;

std::vector<std::string> find_path_matches(const std::string &partial_name) {
    auto path = std::getenv("PATH");
    auto matches = std::vector<std::string>{};

    if (path != nullptr) {
      std::stringstream path_stream(path);
      std::string dir;
      while(std::getline(path_stream, dir, os_pathsep)) {
        fs::path sandbox{dir};
        for (auto const& dir_entry : fs::directory_iterator{sandbox}) {
          auto const& stem = dir_entry.path().stem().string();
          if (stem.starts_with(partial_name) && access(dir_entry.path().c_str(), X_OK) == 0) {
            matches.push_back(stem);
          }
        }
      }
    }
    return matches;
}

char* completion_generator(const char* text, int state) {
  // This function is called with state=0 the first time; subsequent calls are
  // with a nonzero state. state=0 can be used to perform one-time
  // initialization for this completion session.
  static std::vector<std::string> matches;
  static size_t match_index = 0;

  if (state == 0) {
    // During initialization, compute the actual matches for 'text' and keep
    // them in a static vector.
    matches.clear();
    match_index = 0;

    // Collect a vector of matches: vocabulary words that begin with text.
    std::string textstr = std::string(text);
    for (const std::string& word : c_builtins) {
      if (textstr.empty() || word.starts_with(textstr)) {
        matches.push_back(word);
      }
    }
    // Also add matches from the PATH.
    auto path_matches = find_path_matches(textstr);
    matches.insert(matches.end(), path_matches.begin(), path_matches.end());
  }

  if (match_index >= matches.size()) {
    // We return nullptr to notify the caller no more matches are available.
    return nullptr;
  } else {
    // Return a malloc'd char* for the match. The caller frees it.
    return strdup(matches[match_index++].c_str());
  }
}

char** completer(const char* text, int start, int end) {
  if (start == 0) {
      return rl_completion_matches(text, completion_generator);
    } else {
      return nullptr;
    }
}

void initialize_readline() {
  rl_attempted_completion_function = completer;
  shell::initialize_history();
}

int main() {
  initialize_readline();

  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  char* buf;
  while ((buf = readline("$ ")) != nullptr) {
    auto input = std::string(buf);
    if (strlen(buf) > 0) {
      shell::add_history(input);
    }

    Lexer lex(input);
    Parser parser(lex);

    // auto lex_result = lex.lex();
    // for (const auto& token : lex_result) {
    //   std::cout << token << " ";
    // }
    // std::cout << std::endl;
    
    // auto parse_result = parser.parse();
    // std::cout << *parse_result << " ";
    // std::cout << std::endl;

    CommandVisitor(parser).execute();

    // readline malloc's a new buffer every time.
    free(buf);
  }
}
