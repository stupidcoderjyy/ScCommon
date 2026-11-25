//
// Created by PC on 2026/11/15.
//

#pragma once
#include "../common/type_list.h"

namespace sc::json {

// 不抛出异常，程序不会崩溃
struct MuteError {};

// JsonOwner 中 ToString 和 ToStream 输出格式化文本
struct PrintFormatted {};

// 在json的读取和写入中，是否将枚举类型关联到字段名称，默认为关联到值
struct EnumByName {};

// 是否使用别名查询或写入字段
struct FieldByAlias {};

// JsonWriter: 当optional无值的时候，是否设为null，默认状态下不写入
struct NullOnNoValue;

template <typename P>
concept JsonPolicy = TypeList<MuteError, PrintFormatted, EnumByName,
                              FieldByAlias, NullOnNoValue>::Contains<P>();

template <JsonPolicy... Ps0>
struct Policies {
  template <JsonPolicy P, JsonPolicy... Ps1>
  static consteval bool Contains() {
    if constexpr (sizeof...(Ps1) == 0) {
      return TypeList<Ps0...>::template Contains<P>();
    } else {
      return TypeList<Ps1...>::template Contains<P>();
    }
  }
};

}  // namespace sc::json
