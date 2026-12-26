// JSON (nlohmann::ordered_json) to jinja2::Value, as bench/jinja2cpp_bench.cpp passes its data:
// the eager conversion a host does. Shared by robustness_driver and injection_probe.
#pragma once

#include "engine_runner.h"

#include <jinja2cpp/value.h>

namespace engine_bench
{
inline jinja2::Value ToValue(const Json& j)
{
    switch (j.type())
    {
    case Json::value_t::null:
        return jinja2::Value(jinja2::NoneValue());
    case Json::value_t::boolean:
        return jinja2::Value(j.get<bool>());
    case Json::value_t::number_integer:
        return jinja2::Value(j.get<int64_t>());
    case Json::value_t::number_unsigned:
        // above INT64_MAX the Value holds a BigInt, as jinja2::ToValue does for the parity suite
        return jinja2::Value(j.get<uint64_t>());
    case Json::value_t::number_float:
        return jinja2::Value(j.get<double>());
    case Json::value_t::string:
        return jinja2::Value(j.get<std::string>());
    case Json::value_t::array:
    {
        jinja2::ValuesList list;
        for (const auto& item : j)
        {
            list.push_back(ToValue(item));
        }
        return jinja2::Value(std::move(list));
    }
    case Json::value_t::object:
    {
        jinja2::ValuesMap map;
        for (const auto& item : j.items())
        {
            map.emplace(item.key(), ToValue(item.value()));
        }
        return jinja2::Value(std::move(map));
    }
    default:
        return {};
    }
}
} // namespace engine_bench
