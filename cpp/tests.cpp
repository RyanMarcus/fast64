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

#include <catch2/catch_test_macros.hpp>
#include "fast64.hpp"
#include <vector>
#include <limits>

using namespace fast64;

TEST_CASE("u64_small - Small uint64_t tree", "[uint64_t]") {
    std::vector<std::uint64_t> keys = {2, 4, 6, 8};
    std::vector<std::uint64_t> values = {10, 20, 30, 40};

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    SECTION("slow_lookup") {
        REQUIRE(tree.slow_lookup(0) == std::pair{0UL, 10UL});
        REQUIRE(tree.slow_lookup(1) == std::pair{0UL, 10UL});
        REQUIRE(tree.slow_lookup(2) == std::pair{10UL, 20UL});
        REQUIRE(tree.slow_lookup(3) == std::pair{10UL, 20UL});
        REQUIRE(tree.slow_lookup(4) == std::pair{20UL, 30UL});
        REQUIRE(tree.slow_lookup(5) == std::pair{20UL, 30UL});
        REQUIRE(tree.slow_lookup(6) == std::pair{30UL, 40UL});
        REQUIRE(tree.slow_lookup(7) == std::pair{30UL, 40UL});
        REQUIRE(tree.slow_lookup(8) == std::pair{40UL, std::numeric_limits<std::uint64_t>::max()});
    }

    SECTION("fast_lookup") {
        REQUIRE(tree.fast_lookup(0) == std::pair{0UL, 10UL});
        REQUIRE(tree.fast_lookup(1) == std::pair{0UL, 10UL});
        REQUIRE(tree.fast_lookup(2) == std::pair{10UL, 20UL});
        REQUIRE(tree.fast_lookup(3) == std::pair{10UL, 20UL});
        REQUIRE(tree.fast_lookup(4) == std::pair{20UL, 30UL});
        REQUIRE(tree.fast_lookup(5) == std::pair{20UL, 30UL});
        REQUIRE(tree.fast_lookup(6) == std::pair{30UL, 40UL});
        REQUIRE(tree.fast_lookup(7) == std::pair{30UL, 40UL});
        REQUIRE(tree.fast_lookup(8) == std::pair{40UL, std::numeric_limits<std::uint64_t>::max()});
    }
}

TEST_CASE("u32_small - Small uint32_t tree", "[uint32_t]") {
    std::vector<std::uint32_t> keys = {2, 4, 6, 8};
    std::vector<std::uint32_t> values = {10, 20, 30, 40};

    FAST<std::uint32_t> tree(std::move(keys), std::move(values));

    SECTION("slow_lookup") {
        REQUIRE(tree.slow_lookup(0) == std::pair{0U, 10U});
        REQUIRE(tree.slow_lookup(1) == std::pair{0U, 10U});
        REQUIRE(tree.slow_lookup(2) == std::pair{10U, 20U});
        REQUIRE(tree.slow_lookup(3) == std::pair{10U, 20U});
        REQUIRE(tree.slow_lookup(4) == std::pair{20U, 30U});
        REQUIRE(tree.slow_lookup(5) == std::pair{20U, 30U});
        REQUIRE(tree.slow_lookup(6) == std::pair{30U, 40U});
        REQUIRE(tree.slow_lookup(7) == std::pair{30U, 40U});
        REQUIRE(tree.slow_lookup(8) == std::pair{40U, std::numeric_limits<std::uint32_t>::max()});
    }

    SECTION("fast_lookup") {
        REQUIRE(tree.fast_lookup(0) == std::pair{0U, 10U});
        REQUIRE(tree.fast_lookup(1) == std::pair{0U, 10U});
        REQUIRE(tree.fast_lookup(2) == std::pair{10U, 20U});
        REQUIRE(tree.fast_lookup(3) == std::pair{10U, 20U});
        REQUIRE(tree.fast_lookup(4) == std::pair{20U, 30U});
        REQUIRE(tree.fast_lookup(5) == std::pair{20U, 30U});
        REQUIRE(tree.fast_lookup(6) == std::pair{30U, 40U});
        REQUIRE(tree.fast_lookup(7) == std::pair{30U, 40U});
        REQUIRE(tree.fast_lookup(8) == std::pair{40U, std::numeric_limits<std::uint32_t>::max()});
    }
}

TEST_CASE("u64_precise_lookups - Precise lookups with uint64_t", "[uint64_t]") {
    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;

    for (std::uint64_t i = 0; i < 4096; ++i) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    SECTION("slow_lookup") {
        for (std::uint64_t i = 0; i < 4095; ++i) {
            REQUIRE(tree.slow_lookup(i) == std::pair{i, i + 1});
        }
        REQUIRE(tree.slow_lookup(4095) == std::pair{4095UL, std::numeric_limits<std::uint64_t>::max()});
    }

    SECTION("fast_lookup") {
        for (std::uint64_t i = 0; i < 4095; ++i) {
            REQUIRE(tree.fast_lookup(i) == std::pair{i, i + 1});
        }
        REQUIRE(tree.fast_lookup(4095) == std::pair{4095UL, std::numeric_limits<std::uint64_t>::max()});
    }
}

TEST_CASE("u32_precise_lookups - Precise lookups with uint32_t", "[uint32_t]") {
    std::vector<std::uint32_t> keys;
    std::vector<std::uint32_t> values;

    for (std::uint32_t i = 0; i < 4096; ++i) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint32_t> tree(std::move(keys), std::move(values));

    SECTION("slow_lookup") {
        for (std::uint32_t i = 0; i < 4095; ++i) {
            REQUIRE(tree.slow_lookup(i) == std::pair{i, i + 1});
        }
        REQUIRE(tree.slow_lookup(4095) == std::pair{4095U, std::numeric_limits<std::uint32_t>::max()});
    }

    SECTION("fast_lookup") {
        for (std::uint32_t i = 0; i < 4095; ++i) {
            REQUIRE(tree.fast_lookup(i) == std::pair{i, i + 1});
        }
        REQUIRE(tree.fast_lookup(4095) == std::pair{4095U, std::numeric_limits<std::uint32_t>::max()});
    }
}

TEST_CASE("u64_imprecise_lookups - Imprecise lookups with uint64_t", "[uint64_t]") {
    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;

    for (std::uint64_t i = 2; i < 8192; i += 2) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    SECTION("slow_lookup") {
        REQUIRE(tree.slow_lookup(0) == std::pair{0UL, 2UL});

        for (std::uint64_t i = 3; i < 8191; i += 2) {
            REQUIRE(tree.slow_lookup(i) == std::pair{i - 1, i + 1});
        }

        for (std::uint64_t i = 2; i < 8190; i += 2) {
            REQUIRE(tree.slow_lookup(i) == std::pair{i, i + 2});
        }

        REQUIRE(tree.slow_lookup(8190) == std::pair{8190UL, std::numeric_limits<std::uint64_t>::max()});
    }

    SECTION("fast_lookup") {
        REQUIRE(tree.fast_lookup(0) == std::pair{0UL, 2UL});

        for (std::uint64_t i = 3; i < 8191; i += 2) {
            REQUIRE(tree.fast_lookup(i) == std::pair{i - 1, i + 1});
        }

        for (std::uint64_t i = 2; i < 8190; i += 2) {
            REQUIRE(tree.fast_lookup(i) == std::pair{i, i + 2});
        }

        REQUIRE(tree.fast_lookup(8190) == std::pair{8190UL, std::numeric_limits<std::uint64_t>::max()});
    }
}

TEST_CASE("u32_imprecise_lookups - Imprecise lookups with uint32_t", "[uint32_t]") {
    std::vector<std::uint32_t> keys;
    std::vector<std::uint32_t> values;

    for (std::uint32_t i = 2; i < 8192; i += 2) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint32_t> tree(std::move(keys), std::move(values));

    SECTION("slow_lookup") {
        REQUIRE(tree.slow_lookup(0) == std::pair{0U, 2U});

        for (std::uint32_t i = 3; i < 8191; i += 2) {
            REQUIRE(tree.slow_lookup(i) == std::pair{i - 1, i + 1});
        }

        for (std::uint32_t i = 2; i < 8190; i += 2) {
            REQUIRE(tree.slow_lookup(i) == std::pair{i, i + 2});
        }

        REQUIRE(tree.slow_lookup(8190) == std::pair{8190U, std::numeric_limits<std::uint32_t>::max()});
    }

    SECTION("fast_lookup") {
        REQUIRE(tree.fast_lookup(0) == std::pair{0U, 2U});

        for (std::uint32_t i = 3; i < 8191; i += 2) {
            REQUIRE(tree.fast_lookup(i) == std::pair{i - 1, i + 1});
        }

        for (std::uint32_t i = 2; i < 8190; i += 2) {
            REQUIRE(tree.fast_lookup(i) == std::pair{i, i + 2});
        }

        REQUIRE(tree.fast_lookup(8190) == std::pair{8190U, std::numeric_limits<std::uint32_t>::max()});
    }
}

TEST_CASE("Metadata tests", "[metadata]") {
    std::vector<std::uint64_t> keys = {2, 4, 6, 8};
    std::vector<std::uint64_t> values = {10, 20, 30, 40};

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    SECTION("depth") {
        REQUIRE(tree.depth() >= 1);
    }

    SECTION("size") {
        REQUIRE(tree.size() > 0);
    }
}

TEST_CASE("C API - uint64_t", "[c_api][uint64_t]") {
    std::uint64_t keys[] = {2, 4, 6, 8};
    std::uint64_t values[] = {10, 20, 30, 40};

    auto* tree = create_fast64(keys, 4, values, 4);
    REQUIRE(tree != nullptr);

    std::uint64_t out1, out2;

    lookup_fast64(tree, 0, &out1, &out2);
    REQUIRE(out1 == 0);
    REQUIRE(out2 == 10);

    lookup_fast64(tree, 5, &out1, &out2);
    REQUIRE(out1 == 20);
    REQUIRE(out2 == 30);

    lookup_fast64(tree, 8, &out1, &out2);
    REQUIRE(out1 == 40);
    REQUIRE(out2 == std::numeric_limits<std::uint64_t>::max());

    auto size = size_fast64(tree);
    REQUIRE(size > 0);

    destroy_fast64(tree);
}

TEST_CASE("C API - uint32_t", "[c_api][uint32_t]") {
    std::uint32_t keys[] = {2, 4, 6, 8};
    std::uint32_t values[] = {10, 20, 30, 40};

    auto* tree = create_fast32(keys, 4, values, 4);
    REQUIRE(tree != nullptr);

    std::uint32_t out1, out2;

    lookup_fast32(tree, 0, &out1, &out2);
    REQUIRE(out1 == 0);
    REQUIRE(out2 == 10);

    lookup_fast32(tree, 5, &out1, &out2);
    REQUIRE(out1 == 20);
    REQUIRE(out2 == 30);

    lookup_fast32(tree, 8, &out1, &out2);
    REQUIRE(out1 == 40);
    REQUIRE(out2 == std::numeric_limits<std::uint32_t>::max());

    auto size = size_fast32(tree);
    REQUIRE(size > 0);

    destroy_fast32(tree);
}
