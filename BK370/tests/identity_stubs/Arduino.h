#pragma once
#include <string>
#include <cstddef>
using String = std::string;
struct SerialType { void println(const char*){} }; inline SerialType Serial;
