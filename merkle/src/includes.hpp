#pragma once

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifndef BC_STATIC
#define BC_STATIC
#endif

#include <cstdint>
#include <cstddef>

using u64 = std::uint64_t;
using u32 = std::uint32_t;
using u8  = std::uint8_t;

#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include <bitcoin/system.hpp>

#include <src/impl/merkle/merkle.hpp>
using merkle_interface::c_merkle;
