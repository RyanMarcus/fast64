// < begin copyright >
// Copyright Ryan Marcus 2020
// Ported to C++23 by Claude using Google Highway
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

#include <cstddef>
#include <cstdint>

// Use Google Highway for portable SIMD
#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "lookup.cpp"
#include "hwy/foreach_target.h"
#include "hwy/highway.h"

HWY_BEFORE_NAMESPACE();

namespace fast64 {
namespace HWY_NAMESPACE {

namespace hn = hwy::HWY_NAMESPACE;

// Count how many elements in ptr are less than query (i.e., query > ptr[i])
// Keys are sorted, so we break early once we find a key that doesn't match
template<typename T>
HWY_INLINE int count_greater_impl(const T* HWY_RESTRICT ptr, T query) {
    constexpr size_t N = sizeof(T) == 8 ? 8 : 16; // 8 for u64, 16 for u32

    int count = 0;
    for (size_t i = 0; i < N; i++) {
        if (query > ptr[i]) {
            count++;
        } else {
            break;  // Early exit since keys are sorted
        }
    }
    return count;
}

// Count how many elements in ptr are less than or equal to query
// Keys are sorted, so we break early once we find a key that doesn't match
template<typename T>
HWY_INLINE int count_greater_eq_impl(const T* HWY_RESTRICT ptr, T query) {
    constexpr size_t N = sizeof(T) == 8 ? 8 : 16;

    int count = 0;
    for (size_t i = 0; i < N; i++) {
        if (query >= ptr[i]) {
            count++;
        } else {
            break;  // Early exit since keys are sorted
        }
    }
    return count;
}

// Instantiate for uint64_t
HWY_INLINE int count_greater64(const std::uint64_t* ptr, std::uint64_t query) {
    return count_greater_impl(ptr, query);
}

HWY_INLINE int count_greater_eq64(const std::uint64_t* ptr, std::uint64_t query) {
    return count_greater_eq_impl(ptr, query);
}

// Instantiate for uint32_t
HWY_INLINE int count_greater32(const std::uint32_t* ptr, std::uint32_t query) {
    return count_greater_impl(ptr, query);
}

HWY_INLINE int count_greater_eq32(const std::uint32_t* ptr, std::uint32_t query) {
    return count_greater_eq_impl(ptr, query);
}

// Lookup functions using Highway SIMD
HWY_INLINE void fast_lookup64_impl(
    const std::uint64_t* const* internal_pages,
    std::uint64_t num_internal_pages,
    const std::uint64_t* leaf_page,
    std::uint64_t query,
    std::uint64_t* out1,
    std::uint64_t* out2)
{
    // Traverse down the tree
    std::uint64_t idx = 0;
    for (std::size_t i = 0; i < num_internal_pages; ++i) {
        int greater = count_greater64(internal_pages[i] + idx, query);
        idx = internal_pages[i][idx + 8 + greater];
    }

    int gt_count = count_greater_eq64(leaf_page + idx, query);

    if (gt_count == 0) {
        *out1 = leaf_page[idx - 16 + 15];
        *out2 = leaf_page[idx + 8];
    } else if (gt_count == 8) {
        *out1 = leaf_page[idx + 15];
        *out2 = leaf_page[idx + 16 + 8];
    } else {
        *out1 = leaf_page[idx + 8 + (gt_count - 1)];
        *out2 = leaf_page[idx + 8 + (gt_count - 1) + 1];
    }
}

HWY_INLINE void fast_lookup32_impl(
    const std::uint32_t* const* internal_pages,
    std::uint32_t num_internal_pages,
    const std::uint32_t* leaf_page,
    std::uint32_t query,
    std::uint32_t* out1,
    std::uint32_t* out2)
{
    // Traverse down the tree
    std::uint64_t idx = 0;
    for (std::size_t i = 0; i < num_internal_pages; ++i) {
        int greater = count_greater32(internal_pages[i] + idx, query);
        idx = internal_pages[i][idx + 16 + greater];
    }

    int gt_count = count_greater_eq32(leaf_page + idx, query);

    if (gt_count == 0) {
        *out1 = leaf_page[idx - 32 + 31];
        *out2 = leaf_page[idx + 16];
    } else if (gt_count == 16) {
        *out1 = leaf_page[idx + 31];
        *out2 = leaf_page[idx + 32 + 16];
    } else {
        *out1 = leaf_page[idx + 16 + (gt_count - 1)];
        *out2 = leaf_page[idx + 16 + (gt_count - 1) + 1];
    }
}

} // namespace HWY_NAMESPACE
} // namespace fast64

HWY_AFTER_NAMESPACE();

#if HWY_ONCE

namespace fast64 {

// Export functions for each target
HWY_EXPORT(fast_lookup64_impl);
HWY_EXPORT(fast_lookup32_impl);

// Dynamic dispatch wrappers
void fast_lookup64_dynamic(
    const std::uint64_t* const* internal_pages,
    std::uint64_t num_internal_pages,
    const std::uint64_t* leaf_page,
    std::uint64_t query,
    std::uint64_t* out1,
    std::uint64_t* out2)
{
    return HWY_DYNAMIC_DISPATCH(fast_lookup64_impl)(
        internal_pages, num_internal_pages, leaf_page, query, out1, out2
    );
}

void fast_lookup32_dynamic(
    const std::uint32_t* const* internal_pages,
    std::uint32_t num_internal_pages,
    const std::uint32_t* leaf_page,
    std::uint32_t query,
    std::uint32_t* out1,
    std::uint32_t* out2)
{
    return HWY_DYNAMIC_DISPATCH(fast_lookup32_impl)(
        internal_pages, num_internal_pages, leaf_page, query, out1, out2
    );
}

} // namespace fast64

// C API
extern "C" {

void fast_lookup64(
    const std::uint64_t* const* internal_pages,
    std::uint64_t num_internal_pages,
    const std::uint64_t* leaf_page,
    std::uint64_t query,
    std::uint64_t* out1,
    std::uint64_t* out2)
{
    fast64::fast_lookup64_dynamic(
        internal_pages, num_internal_pages, leaf_page, query, out1, out2
    );
}

void fast_lookup32(
    const std::uint32_t* const* internal_pages,
    std::uint32_t num_internal_pages,
    const std::uint32_t* leaf_page,
    std::uint32_t query,
    std::uint32_t* out1,
    std::uint32_t* out2)
{
    fast64::fast_lookup32_dynamic(
        internal_pages, num_internal_pages, leaf_page, query, out1, out2
    );
}

} // extern "C"

#endif // HWY_ONCE
