//
// Created by jiangyuyun3 on 2026/11/12.
//

#ifndef SCCOMMON_CMD_LOOP_H
#define SCCOMMON_CMD_LOOP_H
#include <concepts>
#include <format>
#include <functional>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sc::cmd {
using CmdArgs = std::span<std::string_view>;
using CmdMap =
    std::unordered_map<std::string, std::function<void(CmdArgs)>>;

template <typename F>
concept CmdCallback = std::invocable<F&, CmdArgs>;

template <typename F>
concept CmdCallbackPred = std::invocable<F&, CmdArgs> &&
                          std::same_as<std::invoke_result_t<F&, CmdArgs>, bool>;

class CmdLoop {
 public:
  template <CmdCallback Func, CmdCallbackPred Pred>
  void AddCommand(
      std::string_view name, Func&& func, Pred&& pred = [](CmdArgs) { return true; }) {
    commands_[std::string{name}] =
        [func = std::forward<Func>(func), pred = std::forward<Pred>(pred),
         name = std::string{name}](const CmdArgs& args) mutable {
          if (!std::invoke(pred, args)) {
            throw std::runtime_error("Command predicate rejected: " + name);
          }
          std::invoke(func, args);
        };
  }

  void Run() {
    std::string cmd;
    while (true) {
      std::cout << '>' << std::flush;
      if (!std::getline(std::cin, cmd)) {
        break;
      }
      auto parts = SplitCmd(cmd);
      if (parts.empty()) {
        continue;
      }
      const auto cmd_name = parts.front();
      if (const auto it = commands_.find(std::string{cmd_name});
          it != commands_.end()) {
        try {
          it->second(CmdArgs{parts}.subspan(1));
        } catch (std::exception& e) {
          std::cerr << std::format("Failed to run command '{}': {}", cmd,
                                   e.what())
                    << std::endl;
          std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
      }
    }
  }

 private:
  static std::vector<std::string_view> SplitCmd(std::string_view cmd) {
    std::vector<std::string_view> parts;
    std::string_view remaining = cmd;
    while (true) {
      const auto begin = remaining.find_first_not_of(" \t");
      if (begin == std::string_view::npos) {
        break;
      }
      remaining.remove_prefix(begin);
      const auto end = remaining.find_first_of(" \t");
      parts.emplace_back(remaining.substr(0, end));
      if (end == std::string_view::npos) {
        break;
      }
      remaining.remove_prefix(end);
    }
    return parts;
  }

  CmdMap commands_;
};

}  // namespace sc::cmd

#endif  // SCCOMMON_CMD_LOOP_H
