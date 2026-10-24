//
// Created by PC on 2026/10/23.
//

#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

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
      R"("s":"hello","list":[1,2,3,4,5],"obj":{"x":1,"y":2,"z":3}})"));
  JsonView view(owner);

  std::uint64_t checksum = 0;
  for (std::size_t i = 0; i < iterations; ++i) {
    auto int_value = view.GetF<int>("a.b"_p);
    auto uint_value = view.GetF<unsigned int>("u"_p);
    auto int64_value = view.GetF<std::int64_t>("i64"_p);
    auto uint64_value = view.GetF<std::uint64_t>("u64"_p);
    auto double_value = view.GetF<double>("d"_p);
    auto bool_value = view.GetF<bool>("flag"_p);
    auto string_value = view.GetF<std::string>("s"_p);

    checksum += static_cast<std::uint64_t>(int_value);
    checksum += uint_value;
    checksum += static_cast<std::uint64_t>(int64_value);
    checksum += uint64_value;
    checksum += static_cast<std::uint64_t>(double_value);
    checksum += bool_value;
    checksum += string_value.size();
  }

  std::cout << checksum << '\n';
}
