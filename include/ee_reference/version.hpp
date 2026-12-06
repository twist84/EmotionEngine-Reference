#pragma once

#include <string_view>

namespace ee_reference
{
// Package release and source schema are separate from the consumer contract.
inline constexpr unsigned version_major = 0;
inline constexpr unsigned version_minor = 1;
inline constexpr unsigned version_patch = 0;
inline constexpr std::string_view version_string = "0.1.0";
inline constexpr unsigned interface_version = 1;
inline constexpr unsigned interchange_version = 1;
}
