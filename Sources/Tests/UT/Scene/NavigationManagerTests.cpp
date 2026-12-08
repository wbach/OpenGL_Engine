#include <atomic>
#include <thread>
#include <vector>

#include "GameEngine/Components/Physics/CapsuleShape.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Components/Renderer/Terrain/TerrainRendererComponent.h"
#include "GameEngine/Scene/Navigation/GridNavigation.h"
#include "Tests/UT/EngineBasedTest.h"

// using namespace GameEngine;
// using namespace GameEngine::Components;
using namespace ::testing;

struct NavigationManagerTests : public EngineBasedTest
{
    void SetUp() override
    {
        EngineBasedTest::SetUp();

        PrepareTerrainObject();
        Update(Core::Time::Delta::zero());

        sut_ = scene->GetNavigationManager();

        EXPECT_TRUE(sut_->IsProviderCreated());
        LOG_DEBUG << "Test case started.";
    }

    void PrepareTerrainObject()
    {
        if (scene->GetGameObject("Terrain"))
        {
            LOG_DEBUG << "Terrain object already exists in the scene.";
            return;
        }

        auto terrainObject     = scene->CreateGameObject("Terrain");
        auto& terrainComponent = terrainObject->AddComponent<TerrainRendererComponent>();
        Utils::Image heightMapImage(14, 14, 1);
        heightMapImage.allocateImage<float>();
        float tiledSize = 10.f;
        heightMap_      = std::make_unique<HeightMap>(*graphicsApi, TextureParameters{}, File{}, std::move(heightMapImage));
        terrainComponent.setTexture(*heightMap_, tiledSize, TerrainTextureType::heightmap);

        terrainObject->SetLayer(static_cast<uint32_t>(Layer::Terrain));
        terrainObject->SetWorldScale(vec3(14));
        scene->AddGameObject(std::move(terrainObject));
        scene->ProcessEvents();
    }

    GameObject* PrepareDynamicGameObject(const std::string& name, const vec3& position, Physics::RigidbodyId rigidbodyId)
    {
        static IdType id = 0;
        EXPECT_CALL(*GetPhysicsApiMock(), CreateCapsuleColider(_, _, _, _)).WillRepeatedly(Return(id++));
        EXPECT_CALL(*GetPhysicsApiMock(), CreateRigidbody(_, _, _, _, _, _)).WillRepeatedly(Return(rigidbodyId));

        auto gameObject = scene->CreateGameObject(name);
        gameObject->AddComponent<Components::CapsuleShape>();
        gameObject->AddComponent<Components::Rigidbody>().SetIsStatic(false);
        gameObject->SetWorldPosition(position);

        auto gameObjectPtr = gameObject.get();
        scene->AddGameObject(std::move(gameObject));
        scene->ProcessEvents();

        return gameObjectPtr;
    }

    std::vector<IdType> GetObjectsInBoxMock(const vec3& queryCenter, const vec3& halfExtents,
                                            const std::vector<std::pair<Physics::RigidbodyId, vec3>>& objects)
    {
        std::vector<IdType> result;
        LOG_DEBUG << "getObjectsInBox center: " << queryCenter << " halfExtents: " << halfExtents;
        for (const auto& [id, position] : objects)
        {
            const vec3 delta = glm::abs(position - queryCenter);
            LOG_DEBUG << "Object ID: " << id << " position: " << position << " delta: " << delta;
            if (delta.x <= halfExtents.x && delta.y <= halfExtents.y && delta.z <= halfExtents.z)
            {
                result.push_back(*id);
            }
        }

        return result;
    }

    void DumpGrid(const std::vector<vec3>& path = {}, std::optional<vec3> start = std::nullopt,
                  std::optional<vec3> end = std::nullopt, const std::vector<std::pair<char, vec3>>& objects = {})
    {
        auto gridNavigation = dynamic_cast<GridNavigation*>(sut_->GetNavigationProvider().get());
        const auto& nodes   = gridNavigation->GetNodes();

        const auto height   = gridNavigation->GetHeight();
        const auto width    = gridNavigation->GetWidth();
        const auto origin   = gridNavigation->GetOrigin();
        const auto cellSize = gridNavigation->GetCellSize();

        std::vector<std::string> display(height, std::string(width, '.'));

        for (int z = 0; z < height; ++z)
        {
            for (int x = 0; x < width; ++x)
            {
                if (!nodes[z * width + x].IsWalkable())
                    display[z][x] = '#';
            }
        }

        auto worldToLocalIdx = [&](const vec3& p) -> std::pair<int, int>
        {
            int x = static_cast<int>(std::floor((p.x - origin.x) / cellSize));
            int z = static_cast<int>(std::floor((p.z - origin.z) / cellSize));
            return {x, z};
        };

        auto markPosition = [&](const vec3& p, char symbol)
        {
            auto [x, z] = worldToLocalIdx(p);

            if (x >= 0 && x < width && z >= 0 && z < height)
                display[z][x] = symbol;
        };

        for (const auto& p : path)
            markPosition(p, '*');

        for (const auto& [symbol, position] : objects)
            markPosition(position, symbol);

        if (start)
            markPosition(*start, 'S');

        if (end)
            markPosition(*end, 'T');

        std::string output =
            "\n--- GRID VISUALIZATION ---\n"
            ". = Walkable, # = Blocked, * = Path, S = Start, T = Target\n";

        for (int z = height - 1; z >= 0; --z)
            output += display[z] + "\n";

        output += "--------------------------";

        LOG_DEBUG << output;
    }

    NavigationManager* sut_{nullptr};
    std::unique_ptr<HeightMap> heightMap_{nullptr};
};

TEST_F(NavigationManagerTests, EnemyRayCastToPlayerPositionOnEmptyField)
{
    const vec3 playerPosition(-5, 0, 0);
    const vec3 enemyPosition(6, 0, 0);

    const Physics::RigidbodyId playerPhysicsId = 100;
    const Physics::RigidbodyId enemyPhysicsId  = 101;

    auto player = PrepareDynamicGameObject("Player", playerPosition, playerPhysicsId);
    auto enemy  = PrepareDynamicGameObject("Enemy", enemyPosition, enemyPhysicsId);
    BoundingBox bb(playerPosition, playerPosition + vec3(0.5f, 1.80f, 0.5f));
    BoundingBox bb2(enemyPosition, enemyPosition + vec3(0.5f, 1.80f, 0.5f));
    EXPECT_CALL(*GetPhysicsApiMock(), getBoundingBox(playerPhysicsId)).WillOnce(Return(bb));
    EXPECT_CALL(*GetPhysicsApiMock(), getBoundingBox(enemyPhysicsId)).WillOnce(Return(bb2));

    std::vector<std::pair<Physics::RigidbodyId, vec3>> physicsObjects = {{playerPhysicsId, playerPosition},
                                                                         {enemyPhysicsId, enemyPosition}};

    EXPECT_CALL(*GetPhysicsApiMock(), getObjectsInBox(_, _))
        .WillRepeatedly(Invoke([&](const vec3& center, const vec3& halfExtents)
                               { return GetObjectsInBoxMock(center, halfExtents, physicsObjects); }));

    Update(Core::Time::Delta::zero());

    EXPECT_EQ(sut_->GetInitializedDynamicObjectsCount(), 2);
    DumpGrid();
    DumpGrid({}, enemyPosition, playerPosition);

    // prevent self collisions
    INavigationProvider::IgnoredGameObjects ignoredList = {player->GetId(), enemy->GetId()};
    EXPECT_TRUE(sut_->Raycast(enemyPosition, playerPosition, ignoredList)) << "Raycast should succeed on an empty field!";
}

TEST_F(NavigationManagerTests, ParallelPathfindingWhileDynamicObjectMoves)
{
    const Physics::RigidbodyId playerPhysicsId = 200;
    vec3 playerPosition(0.f, 0.f, 0.f);
    auto player = PrepareDynamicGameObject("Player", playerPosition, playerPhysicsId);

    auto makeBb = [](const vec3& p) { return BoundingBox(p, p + vec3(0.5f, 1.80f, 0.5f)); };

    EXPECT_CALL(*GetPhysicsApiMock(), getBoundingBox(playerPhysicsId))
        .WillRepeatedly(Invoke([&](const Physics::RigidbodyId&) { return makeBb(playerPosition); }));

    std::vector<std::pair<Physics::RigidbodyId, vec3>> physicsObjects = {{playerPhysicsId, playerPosition}};
    EXPECT_CALL(*GetPhysicsApiMock(), getObjectsInBox(_, _))
        .WillRepeatedly(Invoke([&](const vec3& center, const vec3& halfExtents)
                               { return GetObjectsInBoxMock(center, halfExtents, physicsObjects); }));

    Update(Core::Time::Delta::zero());
    EXPECT_EQ(sut_->GetInitializedDynamicObjectsCount(), 1);

    const std::vector<std::pair<vec3, vec3>> queries = {
        {{-5.f, 0.f, -5.f}, {5.f, 0.f, 5.f}}, {{5.f, 0.f, -5.f}, {-5.f, 0.f, 5.f}}, {{-5.f, 0.f, 5.f}, {5.f, 0.f, -5.f}},
        {{5.f, 0.f, 5.f}, {-5.f, 0.f, -5.f}}, {{-6.f, 0.f, 0.f}, {6.f, 0.f, 0.f}},  {{0.f, 0.f, -6.f}, {0.f, 0.f, 6.f}},
    };

    std::atomic<bool> running{true};
    std::atomic<int> completedQueries{0};
    std::atomic<int> nonEmptyPaths{0};

    constexpr int workerCount = 8;
    std::vector<std::thread> workers;
    workers.reserve(workerCount);

    for (int i = 0; i < workerCount; ++i)
    {
        workers.emplace_back(
            [&, workerIndex = i]()
            {
                while (running.load(std::memory_order_relaxed))
                {
                    const auto& [start, end] = queries[workerIndex % queries.size()];
                    std::vector<vec3> path;
                    if (workerIndex % 2 == 0)
                    {
                        path = sut_->CalculatePath(*player, start, end);
                    }
                    else
                    {
                        path = sut_->CalculatePath(start, end);
                    }

                    completedQueries.fetch_add(1, std::memory_order_relaxed);
                    if (not path.empty())
                    {
                        nonEmptyPaths.fetch_add(1, std::memory_order_relaxed);
                    }

                    sut_->Raycast(start, end, {player->GetId()});
                }
            });
    }

    constexpr int moveSteps = 40;
    for (int step = 0; step < moveSteps; ++step)
    {
        const float t  = static_cast<float>(step) / static_cast<float>(moveSteps - 1);
        playerPosition = vec3(-4.f + 8.f * t, 0.f, 0.f);
        player->SetWorldPosition(playerPosition);
        physicsObjects[0].second = playerPosition;
        Update(Core::Time::Delta::zero());
    }

    running = false;
    for (auto& worker : workers)
    {
        worker.join();
    }

    DumpGrid({}, queries.front().first, queries.front().second, {{'P', playerPosition}});

    LOG_DEBUG << "Parallel queries: " << completedQueries.load() << ", non-empty paths: " << nonEmptyPaths.load();

    EXPECT_GT(completedQueries.load(), workerCount);
    EXPECT_GT(nonEmptyPaths.load(), 0);
    EXPECT_TRUE(sut_->IsProviderCreated());
}
