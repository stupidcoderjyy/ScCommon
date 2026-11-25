//
// Created by jiangyuyun3 on 2026/11/18.
//

#pragma once

#include "json/json_array_view.h"
#include "json/json_object_view.h"
#include "json/json_owner.h"
#include "json/json_view.h"
#include "json/json_writer.h"

#if defined(__has_include)
#if __has_include(<nlohmann/json.hpp>)
#include "json/traits/nlohmann.h"
#endif
#if __has_include(<rapidjson/document.h>)
#include "json/traits/rapidjson.h"
#endif
#if __has_include(<json/json.h>)
#include "json/traits/jsoncpp.h"
#endif
#endif
