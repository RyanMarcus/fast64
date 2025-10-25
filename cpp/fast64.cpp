// < begin copyright >
// Copyright Ryan Marcus 2020
// Ported to C++23 by Claude
//
// This file is part of fast64.
//
// fast64 is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// fast64 is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with fast64.  If not, see <http://www.gnu.org/licenses/>.
//
// < end copyright >

#include "fast64.hpp"
#include <algorithm>
#include <memory>

// C API implementations
extern "C" {

// uint64_t API
fast64::FAST<std::uint64_t>* create_fast64(
    const std::uint64_t* keys,
    std::uint64_t num_keys,
    const std::uint64_t* values,
    std::uint64_t num_values)
{
    std::vector<std::uint64_t> key_vec(keys, keys + num_keys);
    std::vector<std::uint64_t> val_vec(values, values + num_values);

    return new fast64::FAST<std::uint64_t>(std::move(key_vec), std::move(val_vec));
}

void lookup_fast64(
    const fast64::FAST<std::uint64_t>* tree,
    std::uint64_t key,
    std::uint64_t* out1,
    std::uint64_t* out2)
{
    auto [v1, v2] = tree->fast_lookup(key);
    *out1 = v1;
    *out2 = v2;
}

void destroy_fast64(fast64::FAST<std::uint64_t>* tree) {
    delete tree;
}

std::uint64_t size_fast64(const fast64::FAST<std::uint64_t>* tree) {
    return tree->size();
}

// uint32_t API
fast64::FAST<std::uint32_t>* create_fast32(
    const std::uint32_t* keys,
    std::uint32_t num_keys,
    const std::uint32_t* values,
    std::uint32_t num_values)
{
    std::vector<std::uint32_t> key_vec(keys, keys + num_keys);
    std::vector<std::uint32_t> val_vec(values, values + num_values);

    return new fast64::FAST<std::uint32_t>(std::move(key_vec), std::move(val_vec));
}

void lookup_fast32(
    const fast64::FAST<std::uint32_t>* tree,
    std::uint32_t key,
    std::uint32_t* out1,
    std::uint32_t* out2)
{
    auto [v1, v2] = tree->fast_lookup(key);
    *out1 = v1;
    *out2 = v2;
}

void destroy_fast32(fast64::FAST<std::uint32_t>* tree) {
    delete tree;
}

std::uint64_t size_fast32(const fast64::FAST<std::uint32_t>* tree) {
    return tree->size();
}

} // extern "C"
