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
#include <random>
#include <iostream>

using namespace fast64;

// Small tree benchmarks (4096 keys)
static void BM_SmallTree_SlowLookup(benchmark::State& state) {
    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;

    for (std::uint64_t i = 0; i < 4096; ++i) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    std::cout << "Small tree - depth: " << tree.depth()
              << ", size: " << tree.size() << " bytes\n";

    for (auto _ : state) {
        for (std::uint64_t i = 0; i < 4095; ++i) {
            benchmark::DoNotOptimize(tree.slow_lookup(i));
        }
    }
}
BENCHMARK(BM_SmallTree_SlowLookup);

static void BM_SmallTree_FastLookup(benchmark::State& state) {
    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;

    for (std::uint64_t i = 0; i < 4096; ++i) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    for (auto _ : state) {
        for (std::uint64_t i = 0; i < 4095; ++i) {
            benchmark::DoNotOptimize(tree.fast_lookup(i));
        }
    }
}
BENCHMARK(BM_SmallTree_FastLookup);

// Large tree benchmarks (200M keys)
// Note: This allocates ~3.2GB of memory, adjust if needed
static void BM_LargeTree_SlowLookup(benchmark::State& state) {
    const std::uint64_t size = 200'000'000;

    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;
    keys.reserve(size);
    values.reserve(size);

    for (std::uint64_t i = 0; i < size; ++i) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    std::cout << "Large tree - depth: " << tree.depth()
              << ", size: " << tree.size() << " bytes\n";

    // Generate random queries
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<std::uint64_t> dist(0, size - 1);

    std::vector<std::uint64_t> queries;
    queries.reserve(2000);
    for (int i = 0; i < 2000; ++i) {
        queries.push_back(dist(gen));
    }

    for (auto _ : state) {
        for (std::uint64_t query : queries) {
            benchmark::DoNotOptimize(tree.slow_lookup(query));
        }
    }
}
BENCHMARK(BM_LargeTree_SlowLookup);

static void BM_LargeTree_FastLookup(benchmark::State& state) {
    const std::uint64_t size = 200'000'000;

    std::vector<std::uint64_t> keys;
    std::vector<std::uint64_t> values;
    keys.reserve(size);
    values.reserve(size);

    for (std::uint64_t i = 0; i < size; ++i) {
        keys.push_back(i);
        values.push_back(i);
    }

    FAST<std::uint64_t> tree(std::move(keys), std::move(values));

    // Generate random queries
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<std::uint64_t> dist(0, size - 1);

    std::vector<std::uint64_t> queries;
    queries.reserve(2000);
    for (int i = 0; i < 2000; ++i) {
        queries.push_back(dist(gen));
    }

    for (auto _ : state) {
        for (std::uint64_t query : queries) {
            benchmark::DoNotOptimize(tree.fast_lookup(query));
        }
    }
}
BENCHMARK(BM_LargeTree_FastLookup);

BENCHMARK_MAIN();
