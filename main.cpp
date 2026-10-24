//
// Created by PC on 2026/10/23.
//

#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "json/json.hpp"

using namespace sc::json;

int main(int argc, char** argv) {
  std::size_t iterations = 50000000;
  if (argc > 1) {
    iterations = std::stoull(argv[1]);
  }

  JsonOwner<rapidjson::Value> owner(std::string_view(
      R"({"a":{"b":42},"u":7,"i64":-9007199254740993,)"
      R"("u64":9007199254740993,"d":3.5,"flag":true,)"
      R"("s":"hello","list":[1,2,3,4,5],)"
      R"("long_list":[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,)"
      R"(19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,)"
      R"(37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,)"
      R"(55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,)"
      R"(73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,)"
      R"(91,92,93,94,95,96,97,98,99,100],)"
      R"("obj":{"x":1,"y":2,"z":3}})"));
  JsonView view(owner);

  std::uint64_t checksum = 0;
  for (std::size_t i = 0; i < iterations; ++i) {
    auto copied =
        view.Get<std::vector<std::int64_t>, Required>("long_list"_p);
    std::int64_t sum = 0;
    for (const auto value : copied) {
      sum += value;
    }
    checksum += static_cast<std::uint64_t>(copied.front());
    checksum += static_cast<std::uint64_t>(sum);
  }

  std::cout << checksum << '\n';
}
