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
#include <benchmark/benchmark.h>
#include <vector>
#include <map>
#include <random>
#include <iostream>

using namespace fast64;

namespace {
    constexpr unsigned int BENCHMARK_SEED = 42u;

    [[nodiscard]] std::mt19937_64 make_rng() {
        return std::mt19937_64{BENCHMARK_SEED};
    }
}

// Fixture for small tree benchmarks (4K keys)
class SmallTreeFixture : public benchmark::Fixture {
public:
    static constexpr std::uint64_t TREE_SIZE = 4096;
    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;

    void SetUp(const benchmark::State&) override {
        // Pre-generate keys and values (only done once)
        if (keys.empty()) {
            keys.reserve(TREE_SIZE);
            values.reserve(TREE_SIZE);
            for (std::uint64_t i = 0; i < TREE_SIZE; ++i) {
                keys.push_back(i);
                values.push_back(i);
            }
        }
    }
};

// Fixture for medium tree benchmarks (1M keys)
class MediumTreeFixture : public benchmark::Fixture {
public:
    static constexpr std::uint64_t TREE_SIZE = 1'000'000;
    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;
    std::vector<std::uint64_t> queries;

    void SetUp(const benchmark::State&) override {
        // Pre-generate keys, values, and queries (only done once)
        if (keys.empty()) {
            keys.reserve(TREE_SIZE);
            values.reserve(TREE_SIZE);
            for (std::uint64_t i = 0; i < TREE_SIZE; ++i) {
                keys.push_back(i);
                values.push_back(i);
            }

            // Generate random queries
            auto rng = make_rng();
            std::uniform_int_distribution<std::uint64_t> dist(0, TREE_SIZE - 1);
            queries.reserve(2000);
            for (int i = 0; i < 2000; ++i) {
                queries.push_back(dist(rng));
            }
        }
    }
};

//=============================================================================
// Small Tree Benchmarks
//=============================================================================

BENCHMARK_DEFINE_F(SmallTreeFixture, FAST64_SlowLookup)(benchmark::State& state) {
    for (auto _ : state) {
        state.PauseTiming();
        // Build tree outside timing (construction is not what we're measuring)
        std::vector<std::uint64_t> k = keys;  // Copy
        std::vector<std::uint64_t> v = values;
        FAST<std::uint64_t> tree(std::move(k), std::move(v));
        state.ResumeTiming();

        // Time only the lookups
        for (std::uint64_t i = 0; i < TREE_SIZE - 1; ++i) {
            benchmark::DoNotOptimize(tree.slow_lookup(i));
        }
    }
}
BENCHMARK_REGISTER_F(SmallTreeFixture, FAST64_SlowLookup);

BENCHMARK_DEFINE_F(SmallTreeFixture, FAST64_FastLookup)(benchmark::State& state) {
    for (auto _ : state) {
        state.PauseTiming();
        std::vector<std::uint64_t> k = keys;
        std::vector<std::uint64_t> v = values;
        FAST<std::uint64_t> tree(std::move(k), std::move(v));
        state.ResumeTiming();

        for (std::uint64_t i = 0; i < TREE_SIZE - 1; ++i) {
            benchmark::DoNotOptimize(tree.fast_lookup(i));
        }
    }
}
BENCHMARK_REGISTER_F(SmallTreeFixture, FAST64_FastLookup);

BENCHMARK_DEFINE_F(SmallTreeFixture, StdMap_Lookup)(benchmark::State& state) {
    for (auto _ : state) {
        state.PauseTiming();
        std::map<std::uint64_t, std::uint64_t> tree;
        for (std::uint64_t i = 0; i < TREE_SIZE; ++i) {
            tree[i] = i;
        }
        state.ResumeTiming();

        for (std::uint64_t i = 0; i < TREE_SIZE - 1; ++i) {
            auto it = tree.lower_bound(i);
            benchmark::DoNotOptimize(it);
        }
    }
}
BENCHMARK_REGISTER_F(SmallTreeFixture, StdMap_Lookup);

//=============================================================================
// Medium Tree Benchmarks (Random Queries)
//=============================================================================

BENCHMARK_DEFINE_F(MediumTreeFixture, FAST64_FastLookup_Random)(benchmark::State& state) {
    for (auto _ : state) {
        state.PauseTiming();
        std::vector<std::uint64_t> k = keys;
        std::vector<std::uint64_t> v = values;
        FAST<std::uint64_t> tree(std::move(k), std::move(v));
        state.ResumeTiming();

        for (std::uint64_t query : queries) {
            benchmark::DoNotOptimize(tree.fast_lookup(query));
        }
    }
}
BENCHMARK_REGISTER_F(MediumTreeFixture, FAST64_FastLookup_Random);

BENCHMARK_DEFINE_F(MediumTreeFixture, StdMap_Lookup_Random)(benchmark::State& state) {
    for (auto _ : state) {
        state.PauseTiming();
        std::map<std::uint64_t, std::uint64_t> tree;
        for (std::uint64_t i = 0; i < TREE_SIZE; ++i) {
            tree[i] = i;
        }
        state.ResumeTiming();

        for (std::uint64_t query : queries) {
            auto it = tree.lower_bound(query);
            benchmark::DoNotOptimize(it);
        }
    }
}
BENCHMARK_REGISTER_F(MediumTreeFixture, StdMap_Lookup_Random);

BENCHMARK_MAIN();
