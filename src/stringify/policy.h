//
// Created by PC on 2026/11/29.
//

#pragma once
#include "../common/type_list.h"

namespace sc::stringify {

// 不打印字段名称，只打印字段的值
struct NoFieldName{};

// 不打印枚举名称，只打印值
struct NoEnumName{};

template <typename P>
concept StringifyPolicy = TypeList<NoFieldName, NoEnumName>::Contains<P>();

}