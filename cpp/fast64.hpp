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

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>
#include <span>
#include <cassert>
#include <cstring>
#include <new>

namespace fast64 {

// Hardware cache line size detection
// C++17 provides hardware_destructive_interference_size which represents
// the minimum offset between two objects to avoid false sharing (typically the cache line size)
#ifdef __cpp_lib_hardware_interference_size
    inline constexpr std::size_t HARDWARE_CACHE_LINE_SIZE = std::hardware_destructive_interference_size;
#else
    // Fallback: Most modern x86/ARM processors use 64-byte cache lines
    // Some ARM chips use 128 bytes, but 64 is the safe conservative default
    inline constexpr std::size_t HARDWARE_CACHE_LINE_SIZE = 64;
#endif

// FAST layout: We store a full cache line of keys followed by a full cache line of values
// This means we need 2x the hardware cache line size for our logical "page"
// For 64-byte cache lines: 64 bytes of keys + 64 bytes of values = 128 bytes total
inline constexpr std::size_t CACHE_LINE_SIZE = HARDWARE_CACHE_LINE_SIZE * 2;

// Compile-time verification that cache line size is reasonable
static_assert(HARDWARE_CACHE_LINE_SIZE >= 32 && HARDWARE_CACHE_LINE_SIZE <= 256,
              "Hardware cache line size must be between 32 and 256 bytes");
static_assert(CACHE_LINE_SIZE >= 64 && CACHE_LINE_SIZE <= 512,
              "FAST cache line size (2x hardware) must be between 64 and 512 bytes");
static_assert((CACHE_LINE_SIZE & (CACHE_LINE_SIZE - 1)) == 0,
              "CACHE_LINE_SIZE must be a power of 2");

// C++20 Concept replacing Rust's FastKey trait
template<typename T>
concept FastKey = std::copyable<T>
    && std::totally_ordered<T>
    && std::constructible_from<T, std::uint32_t>
    && (std::same_as<T, std::uint32_t> || std::same_as<T, std::uint64_t>);

// Cache-line aligned allocator
template<typename T, std::size_t Alignment = CACHE_LINE_SIZE>
class AlignedAllocator {
public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    template<typename U>
    struct rebind {
        using other = AlignedAllocator<U, Alignment>;
    };

    AlignedAllocator() noexcept = default;

    template<typename U>
    AlignedAllocator(const AlignedAllocator<U, Alignment>&) noexcept {}

    [[nodiscard]] T* allocate(std::size_t n) {
        if (n == 0) return nullptr;

        std::size_t size = n * sizeof(T);
        void* ptr = nullptr;

        #ifdef _WIN32
            ptr = _aligned_malloc(size, Alignment);
            if (!ptr) throw std::bad_alloc();
        #else
            if (posix_memalign(&ptr, Alignment, size) != 0) {
                throw std::bad_alloc();
            }
        #endif

        // Zero the memory
        std::memset(ptr, 0, size);
        return static_cast<T*>(ptr);
    }

    void deallocate(T* ptr, std::size_t) noexcept {
        if (!ptr) return;

        #ifdef _WIN32
            _aligned_free(ptr);
        #else
            free(ptr);
        #endif
    }

    template<typename U>
    bool operator==(const AlignedAllocator<U, Alignment>&) const noexcept {
        return true;
    }
};

// Type alias for aligned vector
template<typename T>
using AlignedVector = std::vector<T, AlignedAllocator<T>>;

// Forward declarations for SIMD lookup functions
extern "C" {
    void fast_lookup64(
        const std::uint64_t* const* internal_pages,
        std::uint64_t num_internal_pages,
        const std::uint64_t* leaf_page,
        std::uint64_t query,
        std::uint64_t* out1,
        std::uint64_t* out2
    );

    void fast_lookup32(
        const std::uint32_t* const* internal_pages,
        std::uint32_t num_internal_pages,
        const std::uint32_t* leaf_page,
        std::uint32_t query,
        std::uint32_t* out1,
        std::uint32_t* out2
    );
}

// Helper functions
template<FastKey T>
[[nodiscard]] AlignedVector<T> copy_to_aligned(std::vector<T>&& inp) {
    AlignedVector<T> result;
    result.reserve(inp.size());
    result.insert(result.end(),
                  std::make_move_iterator(inp.begin()),
                  std::make_move_iterator(inp.end()));
    return result;
}

template<FastKey T>
[[nodiscard]] std::vector<T> layout(std::vector<T>&& left_vals,
                                     std::vector<T>&& right_vals) {
    static_assert(CACHE_LINE_SIZE % sizeof(T) == 0);
    static_assert((CACHE_LINE_SIZE / sizeof(T)) % 2 == 0);

    const std::size_t chunk_size = CACHE_LINE_SIZE / sizeof(T) / 2;
    std::vector<T> result;
    result.reserve(left_vals.size() + right_vals.size());

    std::size_t num_chunks = (left_vals.size() + chunk_size - 1) / chunk_size;

    for (std::size_t chunk_idx = 0; chunk_idx < num_chunks; ++chunk_idx) {
        std::size_t left_start = chunk_idx * chunk_size;
        std::size_t right_start = chunk_idx * chunk_size;

        // Add left chunk (keys)
        for (std::size_t i = 0; i < chunk_size; ++i) {
            if (left_start + i < left_vals.size()) {
                result.push_back(left_vals[left_start + i]);
            } else {
                result.push_back(std::numeric_limits<T>::max());
            }
        }

        // Add right chunk (values)
        for (std::size_t i = 0; i < chunk_size; ++i) {
            if (right_start + i < right_vals.size()) {
                result.push_back(right_vals[right_start + i]);
            } else {
                result.push_back(T{0});
            }
        }
    }

    return result;
}

template<FastKey T>
[[nodiscard]] std::vector<T> build_leaf_layer(std::vector<T>&& keys,
                                                std::vector<T>&& values) {
    assert(keys.size() == values.size());
    return layout(std::move(keys), std::move(values));
}

template<FastKey T>
[[nodiscard]] std::vector<T> build_internal_layer(std::span<const T> prev_layer) {
    const std::size_t step_size = CACHE_LINE_SIZE / sizeof(T);
    assert(prev_layer.size() % step_size == 0);

    std::vector<T> keys;
    std::vector<T> indexes;

    for (std::size_t idx = 0; idx < prev_layer.size(); idx += step_size) {
        // Add the last key of each leaf page to keys
        // and the index of the leaf page to indexes
        T last_key = prev_layer[idx + (step_size / 2) - 1];
        T index = static_cast<T>(idx);

        keys.push_back(last_key);
        indexes.push_back(index);
    }

    return layout(std::move(keys), std::move(indexes));
}

template<FastKey T>
[[nodiscard]] std::size_t count_greater(std::span<const T> data, T key) {
    std::size_t gt_count = 0;
    for (const T& item : data) {
        if (key > item) {
            ++gt_count;
        }
    }
    return gt_count;
}

template<FastKey T>
[[nodiscard]] std::size_t count_greater_eq(std::span<const T> data, T key) {
    std::size_t gt_count = 0;
    for (const T& item : data) {
        if (key >= item) {
            ++gt_count;
        }
    }
    return gt_count;
}

// Main FAST class template
template<FastKey T>
class FAST {
private:
    AlignedVector<T> leaf_layer_;
    std::vector<AlignedVector<T>> internal_layers_;
    std::vector<const T*> internal_ptrs_;
    T min_key_;
    T max_key_;
    T min_val_;
    T max_val_;

public:
    // Constructor
    FAST(std::vector<T> keys, std::vector<T> values)
        : min_key_(*keys.begin()),
          max_key_(*keys.rbegin()),
          min_val_(*values.begin()),
          max_val_(*values.rbegin())
    {
        // Build leaf layer
        leaf_layer_ = copy_to_aligned(build_leaf_layer(std::move(keys), std::move(values)));

        // Build internal layers bottom-up
        std::vector<AlignedVector<T>> temp_layers;
        temp_layers.push_back(copy_to_aligned(build_internal_layer(
            std::span<const T>{leaf_layer_.data(), leaf_layer_.size()}
        )));

        // Keep building until we reach the root
        while (true) {
            const auto& current_top = temp_layers.back();
            std::size_t current_top_len = current_top.size();

            if (current_top_len <= CACHE_LINE_SIZE / sizeof(T)) {
                break;
            }

            temp_layers.push_back(copy_to_aligned(build_internal_layer(
                std::span<const T>{current_top.data(), current_top.size()}
            )));
        }

        // Reverse to get top-down order
        std::reverse(temp_layers.begin(), temp_layers.end());
        internal_layers_ = std::move(temp_layers);

        // Build pointer array for fast lookup
        internal_ptrs_.reserve(internal_layers_.size());
        for (const auto& layer : internal_layers_) {
            internal_ptrs_.push_back(layer.data());
        }
    }

    // Disable copy, enable move
    FAST(const FAST&) = delete;
    FAST& operator=(const FAST&) = delete;
    FAST(FAST&&) noexcept = default;
    FAST& operator=(FAST&&) noexcept = default;

    // Portable (slow) lookup implementation
    [[nodiscard]] std::pair<T, T> slow_lookup(T key) const {
        const std::size_t key_run_size = CACHE_LINE_SIZE / sizeof(T) / 2;

        if (key < min_key_) {
            return {T{0}, min_val_};
        }

        if (key >= max_key_) {
            return {max_val_, std::numeric_limits<T>::max()};
        }

        std::size_t idx = 0;

        // Traverse internal layers
        for (const auto& layer : internal_layers_) {
            std::span<const T> key_span{layer.data() + idx, key_run_size};
            std::size_t gt_count = count_greater(key_span, key);

            assert(gt_count < key_run_size);

            idx = static_cast<std::size_t>(layer[idx + key_run_size + gt_count]);
        }

        // Check the leaf layer
        const std::size_t page_size = key_run_size * 2;
        std::span<const T> leaf_span{leaf_layer_.data() + idx, key_run_size};
        std::size_t gt_count = count_greater_eq(leaf_span, key);

        if (gt_count == 0) {
            // Go back a page to get the lower bound
            T first_idx = leaf_layer_[idx - page_size + (page_size - 1)];
            T second_idx = leaf_layer_[idx + key_run_size];
            return {first_idx, second_idx};
        } else if (gt_count == key_run_size) {
            // Go forward a page to get the upper bound
            T first_idx = leaf_layer_[idx + (page_size - 1)];
            T second_idx = leaf_layer_[idx + page_size + key_run_size];
            return {first_idx, second_idx};
        } else {
            T first_idx = leaf_layer_[idx + key_run_size + (gt_count - 1)];
            T second_idx = leaf_layer_[idx + key_run_size + (gt_count - 1) + 1];
            return {first_idx, second_idx};
        }
    }

    // Fast SIMD lookup - specialized below
    [[nodiscard]] std::pair<T, T> fast_lookup(T key) const
        requires (std::same_as<T, std::uint64_t> || std::same_as<T, std::uint32_t>);

    // Metadata methods
    [[nodiscard]] std::size_t depth() const noexcept {
        return 1 + internal_layers_.size();
    }

    [[nodiscard]] std::size_t size() const noexcept {
        std::size_t internal_size = 0;
        for (const auto& layer : internal_layers_) {
            internal_size += layer.size() * sizeof(T);
        }
        return (leaf_layer_.size() * sizeof(T)) + internal_size;
    }
};

// Template specialization for fast_lookup with uint64_t
template<>
inline std::pair<std::uint64_t, std::uint64_t>
FAST<std::uint64_t>::fast_lookup(std::uint64_t key) const {
    if (key < min_key_) {
        return {0, min_val_};
    }

    if (key >= max_key_) {
        return {max_val_, std::numeric_limits<std::uint64_t>::max()};
    }

    std::uint64_t v1 = 0;
    std::uint64_t v2 = 0;

    fast_lookup64(
        internal_ptrs_.data(),
        internal_ptrs_.size(),
        leaf_layer_.data(),
        key,
        &v1,
        &v2
    );

    return {v1, v2};
}

// Template specialization for fast_lookup with uint32_t
template<>
inline std::pair<std::uint32_t, std::uint32_t>
FAST<std::uint32_t>::fast_lookup(std::uint32_t key) const {
    if (key < min_key_) {
        return {0, min_val_};
    }

    if (key >= max_key_) {
        return {max_val_, std::numeric_limits<std::uint32_t>::max()};
    }

    std::uint32_t v1 = 0;
    std::uint32_t v2 = 0;

    fast_lookup32(
        internal_ptrs_.data(),
        internal_ptrs_.size(),
        leaf_layer_.data(),
        key,
        &v1,
        &v2
    );

    return {v1, v2};
}

} // namespace fast64
