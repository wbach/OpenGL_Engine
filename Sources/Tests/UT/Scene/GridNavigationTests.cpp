#include <Core/Image/Image.h>
#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "GameEngine/Components/Physics/Terrain/TerrainHeightGetter.h"
#include "GameEngine/Resources/Models/BoundingBox.h"
#include "GameEngine/Resources/Models/Model.h"
#include "GameEngine/Resources/Textures/HeightMap.h"
#include "GameEngine/Scene/Navigation/GridNavigation.h"
#include "GraphicsApi/RenderType.h"
#include "Resources/Models/Mesh.h"
#include "Tests/Mocks/Api/GraphicsApiMock.h"

using namespace GameEngine;

namespace
{
const IdType GAME_OBJECT_ID{100};
}

class GridNavigationTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
    }

    void TearDown() override
    {
    }

    void createSut()
    {
        sut = std::make_unique<GridNavigation>(origin, width, height, cellSize);
    }

    Utils::Image createFakeHeightImage(uint32 w, uint32 h)
    {
        Utils::Image img;
        img.width     = w;
        img.height    = h;
        img.channels_ = 1;

        std::vector<float> heights;
        heights.resize(w * h);

        for (uint32 y = 0; y < h; ++y)
        {
            for (uint32 x = 0; x < w; ++x)
            {
                if (x < w / 2)
                {
                    heights[y * w + x] = 0.0f;
                }
                else
                {
                    heights[y * w + x] = 10.0f;
                }
            }
        }

        img.moveData(std::move(heights));
        return img;
    }

    Utils::Image createFlatHeightImage(uint32 w, uint32 h, float height = 0.0f)
    {
        Utils::Image img;
        img.width     = w;
        img.height    = h;
        img.channels_ = 1;

        std::vector<float> heights(w * h, height);
        img.moveData(std::move(heights));

        return img;
    }

    Utils::Image createRampImage(uint32 w, uint32 h)
    {
        Utils::Image img;
        img.width     = w;
        img.height    = h;
        img.channels_ = 1;

        std::vector<float> heights;
        heights.resize(w * h);

        for (uint32 y = 0; y < h; ++y)
        {
            for (uint32 x = 0; x < w; ++x)
            {
                heights[y * w + x] = (static_cast<float>(x) / w) * 2.0f;
            }
        }

        img.moveData(std::move(heights));
        return img;
    }

    TerrainHeightGetter createTerrainHeightGetter(const HeightMap& heightMap)
    {
        vec3 terrainScale(20.0f, 1.0f, 20.0f);
        vec3 terrainPos(0.0f, 0.0f, 0.0f);

        return TerrainHeightGetter(terrainScale, heightMap, terrainPos);
    }

    Model createDummyModel(const std::vector<BoundingBox>& meshesBB = {})
    {
        BoundingBox bb(BoundingBox::NumericLimits{});
        Model model(graphicsApi, bb);

        for (size_t i = 0; i < meshesBB.size(); ++i)
        {
            Mesh mesh(GraphicsApi::RenderType::TRIANGLES, graphicsApi);
            mesh.setBoundingBox(meshesBB[i]);
            mesh.SetTransformMatrix(mat4(1.f));
            model.AddMesh(std::move(mesh));
        }

        return model;
    }

    void DumpGrid(const std::vector<vec3>& path = {}, vec3 start = {0, 0, 0}, vec3 end = {0, 0, 0})
    {
        const auto& nodes = sut->GetNodes();

        std::vector<std::string> display(height, std::string(width, '.'));

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                if (!nodes[y * width + x].IsWalkable())
                {
                    display[y][x] = '#';
                }
            }
        }

        auto worldToLocalIdx = [&](const vec3& p) -> std::pair<int, int>
        {
            int x = static_cast<int>(std::floor((p.x - origin.x) / cellSize));
            int z = static_cast<int>(std::floor((p.z - origin.z) / cellSize));
            return {x, z};
        };

        for (const auto& p : path)
        {
            auto [x, z] = worldToLocalIdx(p);
            if (x >= 0 && x < width && z >= 0 && z < height)
            {
                display[z][x] = '*';
            }
        }

        auto [sx, sz] = worldToLocalIdx(start);
        if (sx >= 0 && sx < width && sz >= 0 && sz < height)
            display[sz][sx] = 'S';

        auto [ex, ez] = worldToLocalIdx(end);
        if (ex >= 0 && ex < width && ez >= 0 && ez < height)
            display[ez][ex] = 'E';

        std::string output =
            "\n--- GRID VISUALIZATION (Origin: " + std::to_string(origin.x) + "," + std::to_string(origin.z) + ") ---\n";

        for (int y = height - 1; y >= 0; --y)
        {
            output += display[y] + "\n";
        }
        output += "--------------------------";

        LOG_DEBUG << output;
    }

protected:
    GraphicsApi::GraphicsApiMock graphicsApi;
    int width      = 10;
    int height     = 10;
    float cellSize = 1.0f;
    vec3 origin{vec3(0)};
    std::unique_ptr<GridNavigation> sut;
};

TEST_F(GridNavigationTest, WorldToGridConversion)
{
    createSut();
    vec3 pos(5.5f, 0.0f, 5.5f);
    auto path = sut->CalculatePath(pos, pos);
    EXPECT_TRUE(path.empty() || path.size() == 1);
}

TEST_F(GridNavigationTest, OutOfBoundsReturnsEmpty)
{
    createSut();
    auto path = sut->CalculatePath({1.0f, 0.0f, 1.0f}, {50.0f, 0.0f, 50.0f});
    EXPECT_TRUE(path.empty());
}

TEST_F(GridNavigationTest, SimpleStraightPath)
{
    createSut();
    vec3 start(0.5f, 0.0f, 0.5f);
    vec3 end(0.5f, 0.0f, 3.5f);

    auto path = sut->CalculatePath(start, end);

    DumpGrid(path, start, end);

    ASSERT_FALSE(path.empty());
    EXPECT_NEAR(path.back().z, 3.5f, 0.1f);
    EXPECT_EQ(path.back().x, 0.5f);
}

TEST_F(GridNavigationTest, ObstacleAvoidance)
{
    createSut();
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 1, 0);
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 1, 1);
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 1, 2);

    glm::vec3 start(0.5f, 0.0f, 1.5f);
    glm::vec3 end(2.5f, 0.0f, 1.5f);

    auto path = sut->CalculatePath(start, end);

    DumpGrid(path, start, end);
    ASSERT_FALSE(path.empty());

    for (const auto& point : path)
    {
        EXPECT_FALSE(point.x == 1.5f && point.z >= 0.0f && point.z <= 2.0f);
    }
}

TEST_F(GridNavigationTest, NoPathFound)
{
    createSut();
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 0, 1);
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 1, 1);
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 1, 0);

    glm::vec3 start(0.5f, 0.0f, 0.5f);
    glm::vec3 end(5.5f, 0.0f, 5.5f);

    auto path = sut->CalculatePath(start, end);

    DumpGrid(path, start, end);

    EXPECT_TRUE(path.empty());
}

TEST_F(GridNavigationTest, CustomPath)
{
    createSut();
    vec3 start(8.5f, 0.0f, 8.5f);
    vec3 end(0.5f, 0.0f, 3.5f);

    for (int x = 2; x < 8; ++x)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 7, x);
    }

    for (int x = 0; x < 8; ++x)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, x, 7);
    }

    auto path = sut->CalculatePath(start, end);

    DumpGrid(path, start, end);

    ASSERT_FALSE(path.empty());
    EXPECT_NEAR(path.back().z, 3.5f, 0.1f);
    EXPECT_EQ(path.back().x, 0.5f);
}

TEST_F(GridNavigationTest, OffsetOriginMapping)
{
    origin = vec3(100.0f, 0.0f, 100.0f);
    createSut();

    const vec3 start(100.5f, 0.0f, 100.5f);  // Indeks [0,0]
    const vec3 end(103.5f, 0.0f, 103.5f);    // Indeks [3,3]

    auto path = sut->CalculatePath(start, end);

    ASSERT_FALSE(path.empty());

    EXPECT_NEAR(path.front().x, 101.5f, 0.1f);
    EXPECT_NEAR(path.front().z, 101.5f, 0.1f);

    EXPECT_NEAR(path.back().x, 103.5f, 0.1f);
    EXPECT_NEAR(path.back().z, 103.5f, 0.1f);
}

TEST_F(GridNavigationTest, OutOfBoundsWithOrigin)
{
    origin = vec3(-50.0f, 0.0f, -50.0f);
    createSut();

    const vec3 start{-60.0f, 0, -60.0f};
    const vec3 end{-45.0f, 0, -45.0f};
    auto path = sut->CalculatePath(start, end);

    DumpGrid(path, start, end);

    EXPECT_TRUE(path.empty());
}

TEST_F(GridNavigationTest, MazeNavigationTest)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;
    createSut();

    vec3 startPos(-9.5f, 0.0f, -9.5f);
    vec3 endPos(9.5f, 0.0f, 9.5f);

    for (int y = 0; y < 15; ++y)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 5, y);
    }

    for (int y = 5; y < 20; ++y)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 10, y);
    }

    for (int y = 0; y < 15; ++y)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 15, y);
    }

    auto path = sut->CalculatePath(startPos, endPos);

    DumpGrid(path, startPos, endPos);

    ASSERT_FALSE(path.empty()) << "Algorytm nie znalazł wyjścia z labiryntu!";

    EXPECT_NEAR(path.back().x, endPos.x, 0.1f);
    EXPECT_NEAR(path.back().z, endPos.z, 0.1f);

    LOG_DEBUG << "Maze path length: " << path.size() << " nodes.";
}

TEST_F(GridNavigationTest, BakeTerrainWithRealHeightMap)
{
    // 1. Setup (Origin -10, Size 20x20)
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;
    createSut();

    // 2. Setup Terrain (Wyspa 0m, potem skok na 10m od połowy mapy)
    uint32 imgSize = 64;
    auto fakeImage = createFakeHeightImage(imgSize, imgSize);
    HeightMap heightMap(graphicsApi, {}, {}, std::move(fakeImage));
    auto heightGetter = createTerrainHeightGetter(heightMap);

    // 3. Bake (Max 30 stopni)
    sut->BakeTerrain(GAME_OBJECT_ID, heightGetter, 30.0f);

    // 4. Weryfikacja struktury siatki
    const auto& nodes = sut->GetNodes();

    // Sprawdzamy czy środek (gdzie jest uskok) jest zablokowany
    // Przy x=0 w świecie jest granica naszego fakeImage (x < w/2)
    int wallIdx = sut->GetIndexFromWorldPos({0.0f, 0.0f, 0.0f});
    ASSERT_NE(wallIdx, -1);
    EXPECT_FALSE(nodes[wallIdx].IsWalkable()) << "Krawędź uskoku powinna być zablokowana!";

    // 5. TEST PATHFINDINGU przez ścianę
    vec3 startPos(-5.0f, 0.0f, 0.0f);  // Po lewej (nisko)
    vec3 endPos(5.0f, 0.0f, 0.0f);     // Po prawej (wysoko)

    auto path = sut->CalculatePath(startPos, endPos);

    // Wizualizacja - powinniśmy zobaczyć pionową linię '#' na środku
    DumpGrid(path, startPos, endPos);

    EXPECT_FALSE(path.empty()) << "NPC powinien wygenerować częściową ścieżkę do momentu napotkania ściany!";

    vec3 finalPathPos = path.back();
    EXPECT_LT(finalPathPos.x, 0.0f) << "Ścieżka powinna urwać się przed ścianą (X powinno być mniejsze od 0)!";
    EXPECT_GE(glm::distance(finalPathPos, endPos), 5.0f) << "NPC nie powinien umieć wspiąć się na pionową ścianę 10m!";

    // 6. Test wysokości punktów (czy A* przepisuje Y z węzłów)
    // Sprawdźmy punkt na płaskim terenie
    int flatIdx = sut->GetIndexFromWorldPos(startPos);
    EXPECT_NEAR(nodes[flatIdx].height, 0.0f, 0.1f);
}

TEST_F(GridNavigationTest, RampClimbTest)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;
    createSut();

    HeightMap heightMap(graphicsApi, {}, {}, createRampImage(64, 64));
    auto heightGetter = createTerrainHeightGetter(heightMap);

    // 30 stopni to dużo więcej niż nasza rampa (0.1m na krok)
    sut->BakeTerrain(GAME_OBJECT_ID, heightGetter, 30.0f);

    vec3 startPos(-8.5f, 0.0f, 0.0f);  // Nisko
    vec3 endPos(8.5f, 0.0f, 0.0f);     // Wysoko

    auto path = sut->CalculatePath(startPos, endPos);

    DumpGrid(path, startPos, endPos);

    ASSERT_FALSE(path.empty());

    // KLUCZOWA ASERCJA: Czy punkty ścieżki mają rosnące Y?
    EXPECT_GT(path.back().y, path.front().y);
    LOG_DEBUG << "Start Y: " << path.front().y << " End Y: " << path.back().y;
}

TEST_F(GridNavigationTest, PathSmoothingTest)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;
    createSut();

    vec3 startPos(-9.5f, 0.0f, -9.5f);
    vec3 endPos(9.5f, 0.0f, 9.5f);

    for (int y = 0; y < 15; ++y)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 5, y);
    }

    for (int y = 5; y < 20; ++y)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 10, y);
    }

    for (int y = 0; y < 15; ++y)
    {
        sut->InObstacleCountInNode(GAME_OBJECT_ID, 15, y);
    }

    auto rawPath = sut->CalculatePath(startPos, endPos);
    ASSERT_FALSE(rawPath.empty());

    // Zachowujemy kopię raw path przed wygładzaniem.
    const auto rawPathBeforeSmoothing = rawPath;

    auto smoothPath = sut->SmoothPath(rawPath);

    LOG_DEBUG << "Raw path nodes: " << rawPath.size();
    LOG_DEBUG << "Smoothed path nodes: " << smoothPath.size();

    DumpGrid(smoothPath, startPos, endPos);

    ASSERT_FALSE(smoothPath.empty());

    for (const auto& point : smoothPath)
    {
        EXPECT_TRUE(sut->IsWalkable(point)) << "Smoothed path enters obstacle at position: " << point.x << ", " << point.y << ", "
                                            << point.z;
    }

    EXPECT_LE(smoothPath.size(), rawPath.size());

    // Wygładzanie nie powinno modyfikować oryginalnej ścieżki.
    ASSERT_EQ(rawPath.size(), rawPathBeforeSmoothing.size());

    for (size_t i = 0; i < rawPath.size(); ++i)
    {
        EXPECT_FLOAT_EQ(rawPath[i].x, rawPathBeforeSmoothing[i].x);
        EXPECT_FLOAT_EQ(rawPath[i].y, rawPathBeforeSmoothing[i].y);
        EXPECT_FLOAT_EQ(rawPath[i].z, rawPathBeforeSmoothing[i].z);
    }
}

TEST_F(GridNavigationTest, RotatedObstacleOBB)
{
    origin = vec3(-5.0f, 0.0f, -5.0f);
    width = height = 10;
    cellSize       = 1.0f;
    createSut();

    auto model = createDummyModel({BoundingBox(vec3(-4.0f, -0.5f, -0.1f), vec3(4.0f, 0.5f, 0.1f))});

    float angle              = glm::radians(45.0f);
    glm::mat4 modelTransform = glm::rotate(glm::mat4(1.0f), angle, vec3(0, 1, 0));

    sut->AddObstacle(GAME_OBJECT_ID, model, modelTransform);
    DumpGrid();

    EXPECT_FALSE(sut->IsWalkable(vec3(0.5f, 0.0f, -0.5f)));
    EXPECT_FALSE(sut->IsWalkable(vec3(-0.5f, 0.0f, 0.5f)));
    EXPECT_TRUE(sut->IsWalkable(vec3(3.0f, 0.0f, 3.0f)));
}

TEST_F(GridNavigationTest, CompareAABBvsOBB)
{
    origin = vec3(-7.0f, 0.0f, -7.0f);
    width = height = 15;
    cellSize       = 1.0f;

    BoundingBox localBox(vec3(-5.0f, -0.5f, -0.1f), vec3(5.0f, 0.5f, 0.1f));
    float angle         = glm::radians(45.0f);
    glm::mat4 transform = glm::rotate(glm::mat4(1.0f), angle, vec3(0, 1, 0));

    createSut();
    BoundingBox worldAABB = localBox.transformed(transform);
    sut->AddObstacle(GAME_OBJECT_ID, worldAABB);
    LOG_DEBUG << "\n--- SCENARIUSZ A: STARE AABB (Puchnące) ---";
    DumpGrid();
    int aabbCount = 0;
    for (const auto& n : sut->GetNodes())
        if (!n.IsWalkable())
            aabbCount++;

    createSut();
    auto model = createDummyModel({localBox});
    sut->AddObstacle(GAME_OBJECT_ID, model, transform);
    LOG_DEBUG << "\n--- SCENARIUSZ B: NOWE OBB (Precyzyjne) ---";
    DumpGrid();
    int obbCount = 0;
    for (const auto& n : sut->GetNodes())
        if (!n.IsWalkable())
            obbCount++;

    LOG_DEBUG << "Zablokowane kafelki AABB: " << aabbCount;
    LOG_DEBUG << "Zablokowane kafelki OBB: " << obbCount;

    EXPECT_GT(aabbCount, obbCount) << "AABB powinno zablokować znacznie więcej miejsca niż OBB!";
}

TEST_F(GridNavigationTest, OBBPaddingTest)
{
    origin = vec3(-5.0f, 0.0f, -5.0f);
    width = height = 10;
    createSut();

    auto model = createDummyModel({BoundingBox(vec3(-4.0f, -0.5f, -0.1f), vec3(4.0f, 0.5f, 0.1f))});

    sut->AddObstacle(GAME_OBJECT_ID, model, glm::mat4(1.0f), 1.0f);

    DumpGrid();

    EXPECT_FALSE(sut->IsWalkable(vec3(0.0f, 0.0f, 0.9f))) << "Punkt w strefie marginesu powinien być zablokowany!";
}

TEST_F(GridNavigationTest, RaycastOnEmptyFlatGrid)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;

    createSut();

    const vec3 start(-9.5f, 0.0f, -9.5f);
    const vec3 end(9.5f, 0.0f, 9.5f);

    EXPECT_TRUE(sut->Raycast(start, end)) << "Raycast should succeed on an empty grid!";
}

TEST_F(GridNavigationTest, RaycastDetectsObstacle)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;

    createSut();

    const vec3 start(-5.5f, 0.0f, 0.5f);
    const vec3 end(5.5f, 0.0f, 0.5f);

    // Przeszkoda na trasie.
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 10, 10);

    EXPECT_FALSE(sut->Raycast(start, end)) << "Raycast should detect an obstacle!";
}

TEST_F(GridNavigationTest, RaycastOnFlatBakedTerrain)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;

    createSut();

    HeightMap heightMap(graphicsApi, {}, {}, createFlatHeightImage(64, 64));

    auto heightGetter = createTerrainHeightGetter(heightMap);

    sut->BakeTerrain(GAME_OBJECT_ID, heightGetter, 30.0f);

    const vec3 start(-9.5f, 0.0f, -9.5f);
    const vec3 end(9.5f, 0.0f, 9.5f);

    EXPECT_TRUE(sut->Raycast(start, end)) << "Raycast should succeed on flat baked terrain!";
}

TEST_F(GridNavigationTest, CalculatePathWithExcludedObstacle)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;
    createSut();

    const vec3 start(-5.5f, 0.0f, 0.5f);
    const vec3 end(5.5f, 0.0f, 0.5f);

    // Block a cell directly between start and end.
    const int obstacleX = 10;
    const int obstacleZ = 10;
    sut->InObstacleCountInNode(GAME_OBJECT_ID, obstacleX, obstacleZ);

    const int excludedIndex               = obstacleZ * width + obstacleX;
    const std::vector<int> excludeIndices = {excludedIndex};

    const auto path = sut->CalculatePath(start, end, {GAME_OBJECT_ID});

    ASSERT_FALSE(path.empty()) << "Path should be found when the obstacle is excluded!";

    EXPECT_EQ(path.back(), end);
}

TEST_F(GridNavigationTest, CalculatePathDoesNotIgnoreOtherObstacles)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;
    createSut();

    const vec3 start(-5.5f, 0.0f, 0.5f);
    const vec3 end(5.5f, 0.0f, 0.5f);

    // Add two obstacles.
    const int excludedX = 8;
    const int obstacleX = 12;
    const int obstacleZ = 10;

    sut->InObstacleCountInNode(GAME_OBJECT_ID, excludedX, obstacleZ);
    sut->InObstacleCountInNode(GAME_OBJECT_ID + 1, obstacleX, obstacleZ);

    // Exclude only the first obstacle.
    const int excludedIndex               = obstacleZ * width + excludedX;
    const std::vector<int> excludeIndices = {excludedIndex};

    const auto path = sut->CalculatePath(start, end, {GAME_OBJECT_ID});

    ASSERT_FALSE(path.empty()) << "A* should find an alternative path around the non-excluded obstacle!";

    EXPECT_EQ(path.back(), end);
}

TEST_F(GridNavigationTest, RaycastBlockedByTerrainSlope)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;

    createSut();

    HeightMap heightMap(graphicsApi, {}, {}, createFakeHeightImage(64, 64));
    auto heightGetter = createTerrainHeightGetter(heightMap);

    sut->BakeTerrain(GAME_OBJECT_ID, heightGetter, 30.0f);

    const vec3 start(-5.0f, 0.0f, 0.0f);
    const vec3 end(5.0f, 0.0f, 0.0f);

    EXPECT_FALSE(sut->Raycast(start, end)) << "Raycast should detect the steep terrain slope!";
}

TEST_F(GridNavigationTest, RaycastOutsideGrid)
{
    origin = vec3(-10.0f, 0.0f, -10.0f);
    width = height = 20;
    cellSize       = 1.0f;

    createSut();

    const vec3 start(-15.0f, 0.0f, 0.0f);
    const vec3 end(5.0f, 0.0f, 0.0f);

    EXPECT_FALSE(sut->Raycast(start, end)) << "Raycast should fail when the start position is outside the grid!";
}

TEST_F(GridNavigationTest, RaycastSamePosition)
{
    createSut();

    const vec3 position(5.5f, 0.0f, 5.5f);

    EXPECT_TRUE(sut->Raycast(position, position)) << "Raycast should succeed when start and end positions are identical!";
}

TEST_F(GridNavigationTest, CalculatePathToUnwalkableTargetReturnsNearestWalkable)
{
    createSut();
    sut->InObstacleCountInNode(GAME_OBJECT_ID, 5, 5);

    const vec3 start(0.5f, 0.0f, 5.5f);
    const vec3 target(5.5f, 0.0f, 5.5f);

    const auto path = sut->CalculatePath(start, target);

    ASSERT_FALSE(path.empty());
    EXPECT_NEAR(path.back().x, 4.5f, 0.1f);
    EXPECT_NEAR(path.back().z, 5.5f, 0.1f);
}
