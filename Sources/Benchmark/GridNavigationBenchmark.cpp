#include <benchmark/benchmark.h>

#include <random>

#include "GameEngine/Scene/Navigation/GridNavigation.h"

// --------------------------------------------
// Pomocnicze funkcje
// --------------------------------------------
static vec3 RandomVec3(std::mt19937& rng, float minX, float maxX, float minZ, float maxZ, float minY = 0.0f, float maxY = 10.0f)
{
    std::uniform_real_distribution<float> distX(minX, maxX);
    std::uniform_real_distribution<float> distZ(minZ, maxZ);
    std::uniform_real_distribution<float> distY(minY, maxY);

    return vec3(distX(rng), distY(rng), distZ(rng));
}

// --------------------------------------------
// Benchmark CalculatePath - prosta sciezka (bez BakeTerrain)
// --------------------------------------------
static void BM_CalculatePath_Simple(benchmark::State& state)
{
    const int gridWidth  = state.range(0);
    const int gridHeight = state.range(1);
    const float cellSize = state.range(2);

    // Utworz siatke
    GameEngine::GridNavigation nav(vec3(0.0f, 0.0f, 0.0f), gridWidth, gridHeight, cellSize);

    // Przygotuj start i target (na otwartym terenie)
    std::mt19937 rng(42 + static_cast<uint32_t>(gridWidth));
    vec3 startPos = RandomVec3(rng, 0.0f, gridWidth * cellSize * 0.25f, 0.0f, gridHeight * cellSize * 0.25f);
    vec3 targetPos =
        RandomVec3(rng, gridWidth * cellSize * 0.75f, gridWidth * cellSize, gridHeight * cellSize * 0.75f, gridHeight * cellSize);

    for (auto _ : state)
    {
        // Oblicz sciezke
        auto path = nav.CalculatePath(startPos, targetPos);

        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations());
}

// --------------------------------------------
// Benchmark CalculatePath - z przeszkodami
// --------------------------------------------
static void BM_CalculatePath_WithObstacles(benchmark::State& state)
{
    const int gridWidth  = state.range(0);
    const int gridHeight = state.range(1);
    const float cellSize = state.range(2);

    // Utworz siatke
    GameEngine::GridNavigation nav(vec3(0.0f, 0.0f, 0.0f), gridWidth, gridHeight, cellSize);

    // Dodaj przeszkody (prosta siatka)
    for (int y = 0; y < gridHeight; y += 4)
    {
        for (int x = 0; x < gridWidth; x += 4)
        {
            nav.InObstacleCountInNode(1, x, y);
        }
    }

    // Przygotuj start i target
    std::mt19937 rng(1337 + static_cast<uint32_t>(gridWidth));
    vec3 startPos = RandomVec3(rng, 0.0f, gridWidth * cellSize * 0.2f, 0.0f, gridHeight * cellSize * 0.2f);
    vec3 targetPos =
        RandomVec3(rng, gridWidth * cellSize * 0.8f, gridWidth * cellSize, gridHeight * cellSize * 0.8f, gridHeight * cellSize);

    for (auto _ : state)
    {
        auto path = nav.CalculatePath(startPos, targetPos);
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations());
}

// --------------------------------------------
// Benchmark CalculatePath - dluga sciezka
// --------------------------------------------
static void BM_CalculatePath_LongPath(benchmark::State& state)
{
    const int gridWidth  = state.range(0);
    const int gridHeight = state.range(1);
    const float cellSize = state.range(2);

    // Utworz siatke
    GameEngine::GridNavigation nav(vec3(0.0f, 0.0f, 0.0f), gridWidth, gridHeight, cellSize);

    // Caly teren jest przejzdzalny (brak przeszkod)
    vec3 startPos(0.5f, 0.0f, 0.5f);
    vec3 targetPos(gridWidth * cellSize - 0.5f, 5.0f, gridHeight * cellSize - 0.5f);

    for (auto _ : state)
    {
        auto path = nav.CalculatePath(startPos, targetPos);
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations());
}

// --------------------------------------------
// Benchmark CalculatePath - z exclude
// --------------------------------------------
static void BM_CalculatePath_WithExclude(benchmark::State& state)
{
    const int gridWidth  = state.range(0);
    const int gridHeight = state.range(1);
    const float cellSize = state.range(2);

    // Utworz siatke
    GameEngine::GridNavigation nav(vec3(0.0f, 0.0f, 0.0f), gridWidth, gridHeight, cellSize);

    // Dodaj przeszkody
    for (int y = 0; y < gridHeight; ++y)
    {
        nav.InObstacleCountInNode(1, gridWidth / 2, y);
    }

    // Przygotuj start i target
    vec3 startPos(0.5f, 0.0f, 0.5f);
    vec3 targetPos(gridWidth * cellSize - 0.5f, 5.0f, gridHeight * cellSize / 2);

    // Exclude jednej przeszkody (sciezka powinna byc mozliwa)
    std::vector<IdType> excludeIds = {1};

    for (auto _ : state)
    {
        auto path = nav.CalculatePath(startPos, targetPos, excludeIds);
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations());
}

// --------------------------------------------
// Rejestracja benchmarkow
// --------------------------------------------

// Rozmiary siatki: 64x64, 128x128, 256x256, 1024x1024
// 2048x2048, 4096x4096
// Cell size: 2.0 metry

BENCHMARK(BM_CalculatePath_Simple)
    ->Args({64, 64, 2})
    ->Args({128, 128, 2})
    ->Args({256, 256, 2})
    ->Args({1024, 1024, 2})
    ->Args({2048, 2048, 2})
    ->Args({4096, 4096, 2});

BENCHMARK(BM_CalculatePath_WithObstacles)
    ->Args({64, 64, 2})
    ->Args({128, 128, 2})
    ->Args({256, 256, 2})
    ->Args({1024, 1024, 2})
    ->Args({2048, 2048, 2})
    ->Args({4096, 4096, 2});

BENCHMARK(BM_CalculatePath_LongPath)
    ->Args({256, 256, 2})
    ->Args({1024, 1024, 2})
    ->Args({2048, 2048, 2})
    ->Args({4096, 4096, 2});

BENCHMARK(BM_CalculatePath_WithExclude)
    ->Args({256, 256, 2})
    ->Args({1024, 1024, 2})
    ->Args({2048, 2048, 2})
    ->Args({4096, 4096, 2});

