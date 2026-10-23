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

struct NestedTarget {
  int x = 0;
  double y = 0;
};

struct ParseTarget {
  std::int64_t id = 0;
  std::string name;
  bool active = false;
  double score = 0;
  std::vector<double> values;
  NestedTarget nested;
};

int main(int argc, char** argv) {
  std::size_t iterations = 10000000;
  if (argc > 1) {
    iterations = std::stoull(argv[1]);
  }

  JsonOwner<rapidjson::Value> owner(std::string_view(
      R"({"id":123456789,"name":"perf-target","active":true,)"
      R"("score":3.14159,"values":[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16],)"
      R"("nested":{"x":7,"y":8.5}})"));
  JsonView<rapidjson::Value> view(owner);

  ParseTarget target;
  std::uint64_t checksum = 0;
  for (std::size_t i = 0; i < iterations; ++i) {
    view.Put<ParseTarget, Required>(""_p, target);
    checksum += static_cast<std::uint64_t>(target.id);
    checksum += target.values.size();
    checksum += static_cast<std::uint64_t>(target.nested.x);
  }

  std::cout << checksum << '\n';
}
