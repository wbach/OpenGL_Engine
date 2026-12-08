#include "GridNavigation.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <utility>

#include "GameEngine/Components/Physics/Terrain/TerrainHeightGetter.h"
#include "GameEngine/Physics/IPhysicsApi.h"
#include "GameEngine/Physics/PhysicsApiTypes.h"
#include "GameEngine/Resources/Models/BoundingBox.h"
#include "GameEngine/Resources/Models/Model.h"
#include "Logger/Log.h"

namespace GameEngine
{

GridNavigation::GridNavigation(const vec3& orgin, int w, int h, float size)
    : width(w)
    , height(h)
    , cellSize(size)
    , origin(orgin)
{
    nodes.resize(width * height);
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int idx              = y * width + x;
            nodes[idx].x         = x;
            nodes[idx].y         = y;
            nodes[idx].obstacles = {};
        }
    }

    auto initialWorkspace = std::make_unique<SearchWorkspace>();
    initialWorkspace->searchState.resize(nodes.size());
    searchWorkspaces.push_back(std::move(initialWorkspace));

    LOG_DEBUG << "\n--- GRID DEBUG (Size: " << width << "x" << height << ", Cell: " << cellSize << ", Origin: " << origin.x << ","
              << origin.z << ") ---";
}
std::vector<vec3> GridNavigation::CalculatePath(const vec3& startPos, const vec3& targetPos,
                                                const std::vector<IdType>& excludeGameObjectIds)
{
    int startIdx  = GetIndexFromWorldPos(startPos);
    int targetIdx = GetIndexFromWorldPos(targetPos);

    if (startIdx == -1 or targetIdx == -1)
    {
        LOG_WARN << "Get index failure for startPos: " << startPos.x << "," << startPos.z << " or targetPos: " << targetPos.x
                 << "," << targetPos.z;
        return {};
    }

    std::shared_lock lk(nodesMutex);

    if (not nodes[targetIdx].IsWalkable(excludeGameObjectIds))
    {
        const int fallbackIdx = FindNearestWalkableIndex(targetIdx, startIdx, excludeGameObjectIds);
        if (fallbackIdx == -1)
        {
            LOG_DEBUG << "Target and nearby area are unwalkable";
            return {};
        }
        targetIdx = fallbackIdx;
    }

    struct ScopedWorkspace
    {
        std::mutex& poolMutex;
        std::vector<std::unique_ptr<SearchWorkspace>>& pool;
        std::unique_ptr<SearchWorkspace> workspace;

        ScopedWorkspace(std::mutex& m, std::vector<std::unique_ptr<SearchWorkspace>>& p, size_t nodeCount)
            : poolMutex(m)
            , pool(p)
        {
            {
                std::lock_guard poolLk(poolMutex);
                if (not pool.empty())
                {
                    workspace = std::move(pool.back());
                    pool.pop_back();
                }
            }
            if (not workspace)
            {
                workspace = std::make_unique<SearchWorkspace>();
            }
            if (workspace->searchState.size() != nodeCount)
            {
                workspace->searchState.resize(nodeCount);
            }
        }

        ~ScopedWorkspace()
        {
            std::lock_guard poolLk(poolMutex);
            pool.push_back(std::move(workspace));
        }
    };

    ScopedWorkspace workspaceGuard(searchPoolMutex, searchWorkspaces, nodes.size());
    auto& workspace        = *workspaceGuard.workspace;
    auto& searchState      = workspace.searchState;
    auto& openHeapBuffer   = workspace.openHeapBuffer;
    auto& searchGeneration = workspace.searchGeneration;

    if (searchGeneration == std::numeric_limits<uint32_t>::max())
    {
        for (auto& state : searchState)
        {
            state.seenGeneration   = 0;
            state.closedGeneration = 0;
        }
        searchGeneration = 1;
    }
    else
    {
        ++searchGeneration;
    }
    const uint32_t gen = searchGeneration;

    const int targetX = nodes[targetIdx].x;
    const int targetY = nodes[targetIdx].y;

    LOG_DEBUG << "DEBUG: StartIdx: " << startIdx << " TargetIdx: " << targetIdx;

    auto& startState          = searchState[startIdx];
    startState.gCost          = 0;
    startState.hCost          = GetDistance(nodes[startIdx].x, nodes[startIdx].y, targetX, targetY);
    startState.parent         = -1;
    startState.seenGeneration = gen;

    openHeapBuffer.clear();
    openHeapBuffer.push_back({startState.hCost, startState.hCost, startIdx});

    int bestPartialIdx  = startIdx;
    uint32_t minHCost   = startState.hCost;

    constexpr std::array<std::pair<int, int>, 8> directions = {{
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1},
        {-1, -1},
        {-1, 1},
        {1, -1},
        {1, 1},
    }};
    constexpr uint32_t diagonalCost = 141;
    constexpr uint32_t straightCost = 100;

    while (not openHeapBuffer.empty())
    {
        std::pop_heap(openHeapBuffer.begin(), openHeapBuffer.end(), std::greater<OpenNode>{});
        const int currentIdx = openHeapBuffer.back().index;
        openHeapBuffer.pop_back();

        auto& currentState = searchState[currentIdx];
        if (currentState.closedGeneration == gen)
        {
            continue;
        }

        if (currentIdx == targetIdx)
        {
            LOG_DEBUG << "RetracePath";
            return RetracePath(startIdx, targetIdx, searchState);
        }

        currentState.closedGeneration = gen;

        if (currentState.hCost < minHCost)
        {
            minHCost       = currentState.hCost;
            bestPartialIdx = currentIdx;
        }

        const int currentX      = nodes[currentIdx].x;
        const int currentY      = nodes[currentIdx].y;
        const uint32_t currentG = currentState.gCost;

        for (const auto& [dx, dy] : directions)
        {
            const int checkX = currentX + dx;
            const int checkY = currentY + dy;

            if (checkX < 0 or checkX >= width or checkY < 0 or checkY >= height)
            {
                continue;
            }

            const int neighborIdx = checkY * width + checkX;
            auto& neighborState   = searchState[neighborIdx];

            if (neighborState.closedGeneration == gen)
            {
                continue;
            }

            if (not nodes[neighborIdx].IsWalkable(excludeGameObjectIds))
            {
                continue;
            }

            const bool isDiagonal = (dx != 0 and dy != 0);
            if (isDiagonal)
            {
                if (not nodes[currentY * width + checkX].IsWalkable(excludeGameObjectIds) or
                    not nodes[checkY * width + currentX].IsWalkable(excludeGameObjectIds))
                {
                    continue;
                }
            }

            const uint32_t stepCost = isDiagonal ? diagonalCost : straightCost;
            const uint32_t newG     = currentG + stepCost;

            if (neighborState.seenGeneration != gen or newG < neighborState.gCost)
            {
                if (neighborState.seenGeneration != gen)
                {
                    neighborState.hCost          = GetDistance(checkX, checkY, targetX, targetY);
                    neighborState.seenGeneration = gen;
                }
                neighborState.gCost  = newG;
                neighborState.parent = currentIdx;

                openHeapBuffer.push_back({newG + neighborState.hCost, neighborState.hCost, neighborIdx});
                std::push_heap(openHeapBuffer.begin(), openHeapBuffer.end(), std::greater<OpenNode>{});
            }
        }
    }

    if (bestPartialIdx != startIdx)
    {
        LOG_DEBUG << "Full path not found, return partial";
        return RetracePath(startIdx, bestPartialIdx, searchState);
    }

    LOG_DEBUG << "return empty";
    return {};
}
bool GridNavigation::IsWalkable(const vec3& position, const IgnoredGameObjects& ignoredGameObjects) const
{
    auto index = GetIndexFromWorldPos(position);

    if (index < 0 or index >= static_cast<int>(nodes.size()))
    {
        return false;
    }

    std::shared_lock lk(nodesMutex);
    return nodes[index].IsWalkable(ignoredGameObjects);
}
void GridNavigation::InObstacleCountInNode(IdType gameObjectId, int x, int y)
{
    std::unique_lock lk(nodesMutex);
    AddObstacleToNodeUnlocked(gameObjectId, x, y);
}
std::vector<NavNode> GridNavigation::GetNodes() const
{
    std::shared_lock lk(nodesMutex);
    return nodes;
}
void GridNavigation::ReadNodes(const std::function<void(const std::vector<NavNode>&)>& reader) const
{
    std::shared_lock lk(nodesMutex);
    reader(nodes);
}
vec2ui GridNavigation::WorldToGrid(const vec3& pos) const
{
    return {(int)(pos.x / cellSize), (int)(pos.z / cellSize)};
}
int GridNavigation::GetIndexFromWorldPos(const vec3& worldPos) const
{
    float localX = worldPos.x - origin.x;
    float localZ = worldPos.z - origin.z;

    int x = static_cast<int>(std::floor(localX / cellSize));
    int z = static_cast<int>(std::floor(localZ / cellSize));

    if (x < 0 or x >= width or z < 0 or z >= height)
        return -1;

    return z * width + x;
}
int GridNavigation::FindNearestWalkableIndex(int targetIdx, int startIdx, const IgnoredGameObjects& excludeGameObjectIds) const
{
    const int targetX = nodes[targetIdx].x;
    const int targetY = nodes[targetIdx].y;
    const int startX  = nodes[startIdx].x;
    const int startY  = nodes[startIdx].y;

    int bestIdx            = -1;
    uint32_t bestTargetDst = std::numeric_limits<uint32_t>::max();
    uint32_t bestStartDst  = std::numeric_limits<uint32_t>::max();

    auto considerCell = [&](int x, int y)
    {
        if (x < 0 or x >= width or y < 0 or y >= height)
        {
            return;
        }
        const int idx = y * width + x;
        if (not nodes[idx].IsWalkable(excludeGameObjectIds))
        {
            return;
        }
        const uint32_t targetDst = GetDistance(x, y, targetX, targetY);
        const uint32_t startDst  = GetDistance(x, y, startX, startY);
        if (targetDst < bestTargetDst or (targetDst == bestTargetDst and startDst < bestStartDst))
        {
            bestTargetDst = targetDst;
            bestStartDst  = startDst;
            bestIdx       = idx;
        }
    };

    constexpr int maxSearchRadius = 64;
    const int maxRadius           = std::min(maxSearchRadius, std::max(width, height));

    for (int r = 1; r <= maxRadius; ++r)
    {
        if (bestIdx != -1 and static_cast<uint32_t>(r) * 100u > bestTargetDst)
        {
            break;
        }

        for (int dx = -r; dx <= r; ++dx)
        {
            considerCell(targetX + dx, targetY - r);
            considerCell(targetX + dx, targetY + r);
        }
        for (int dy = -r + 1; dy <= r - 1; ++dy)
        {
            considerCell(targetX - r, targetY + dy);
            considerCell(targetX + r, targetY + dy);
        }
    }

    return bestIdx;
}
std::vector<vec3> GridNavigation::RetracePath(int startIdx, int endIdx, const std::vector<SearchNodeState>& searchState) const
{
    std::vector<vec3> path;
    int currentIdx = endIdx;

    while (currentIdx != startIdx)
    {
        const auto& currentNode = nodes[currentIdx];
        path.push_back(vec3(origin.x + (currentNode.x * cellSize) + (cellSize * 0.5f), currentNode.height,
                            origin.z + (currentNode.y * cellSize) + (cellSize * 0.5f)));

        currentIdx = searchState[currentIdx].parent;
    }

    std::reverse(path.begin(), path.end());
    return path;
}
uint32_t GridNavigation::GetDistance(int ax, int ay, int bx, int by) const
{
    uint32_t dstX = static_cast<uint32_t>(std::abs(ax - bx));
    uint32_t dstY = static_cast<uint32_t>(std::abs(ay - by));

    if (dstX > dstY)
        return 141u * dstY + 100u * (dstX - dstY);

    return 141u * dstX + 100u * (dstY - dstX);
}
void GridNavigation::AddObstacleToNodeUnlocked(IdType gameObjectId, int x, int y)
{
    if (x >= 0 and x < width and y >= 0 and y < height)
    {
        AddObstacleToNodeIndexUnlocked(gameObjectId, y * width + x);
    }
}
void GridNavigation::AddObstacleToNodeIndexUnlocked(IdType gameObjectId, int idx)
{
    if (idx >= 0 and idx < static_cast<int>(nodes.size()))
    {
        if (nodes[idx].obstacles.insert(gameObjectId).second)
        {
            affectedIdxByObjects[gameObjectId].push_back(idx);
        }
    }
}
void GridNavigation::AddObstacle(IdType gameObjectId, const BoundingBox& box)
{
    auto getX = [&](auto worldX) { return static_cast<int>(std::floor((worldX - origin.x) / cellSize)); };
    auto getZ = [&](auto worldZ) { return static_cast<int>(std::floor((worldZ - origin.z) / cellSize)); };

    auto startX = std::max(0, getX(box.min().x));
    auto endX   = std::min(width - 1, getX(box.max().x));
    auto startZ = std::max(0, getZ(box.min().z));
    auto endZ   = std::min(height - 1, getZ(box.max().z));

    std::unique_lock lk(nodesMutex);
    for (int x = startX; x <= endX; ++x)
    {
        for (int z = startZ; z <= endZ; ++z)
        {
            AddObstacleToNodeUnlocked(gameObjectId, x, z);
        }
    }
}
void GridNavigation::BakeTerrain(IdType gameObjectId, const TerrainHeightGetter& heightGetter, float maxClimbAngle)
{
    float maxSlope = std::tan(glm::radians(maxClimbAngle)) * cellSize;

    std::vector<std::optional<float>> sampledHeights(static_cast<size_t>(width) * static_cast<size_t>(height));
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int idx       = y * width + x;
            vec3 worldPos = GetWorldPosFromIndex(x, y);
            sampledHeights[idx] = heightGetter.GetHeightofTerrain(worldPos.x, worldPos.z);
        }
    }

    std::unique_lock lk(nodesMutex);
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int idx                = y * width + x;
            const auto& h          = sampledHeights[idx];
            if (h.has_value())
            {
                nodes[idx].height = h.value();
                nodes[idx].obstacles.erase(gameObjectId);
            }
            else
            {
                nodes[idx].obstacles = {gameObjectId};
                continue;
            }

            if (x > 0)
            {
                float hPrevX = nodes[idx - 1].height;
                if (std::abs(nodes[idx].height - hPrevX) > maxSlope)
                {
                    nodes[idx].obstacles.insert(gameObjectId);
                    nodes[idx - 1].obstacles.insert(gameObjectId);
                }
            }

            if (y > 0)
            {
                float hPrevY = nodes[idx - width].height;
                if (std::abs(nodes[idx].height - hPrevY) > maxSlope)
                {
                    nodes[idx].obstacles.insert(gameObjectId);
                    nodes[idx - width].obstacles.insert(gameObjectId);
                }
            }
        }
    }
}
vec3 GridNavigation::GetWorldPosFromIndex(int x, int y, float worldHeight) const
{
    return vec3(origin.x + (x * cellSize) + (cellSize * 0.5f), worldHeight, origin.z + (y * cellSize) + (cellSize * 0.5f));
}
std::vector<vec3> GridNavigation::SmoothPath(const std::vector<vec3>& path, const IgnoredGameObjects& ignoredGameObjects) const
{
    if (path.size() < 3)
        return path;

    std::shared_lock lk(nodesMutex);
    std::vector<vec3> smoothedPath;
    smoothedPath.push_back(path[0]);

    size_t currentIndex = 0;
    while (currentIndex < path.size() - 1)
    {
        size_t nextVisibleIndex = currentIndex + 1;

        for (size_t i = currentIndex + 2; i < path.size(); ++i)
        {
            if (HasLineOfSightUnlocked(path[currentIndex], path[i], ignoredGameObjects))
            {
                nextVisibleIndex = i;
            }
            else
            {
                break;
            }
        }

        smoothedPath.push_back(path[nextVisibleIndex]);
        currentIndex = nextVisibleIndex;
    }

    return smoothedPath;
}
bool GridNavigation::HasLineOfSight(const vec3& start, const vec3& end, const IgnoredGameObjects& ignoredGameObjects) const
{
    std::shared_lock lk(nodesMutex);
    return HasLineOfSightUnlocked(start, end, ignoredGameObjects);
}
bool GridNavigation::HasLineOfSightUnlocked(const vec3& start, const vec3& end, const IgnoredGameObjects& ignoredGameObjects) const
{
    float dist     = glm::distance(vec2(start.x, start.z), vec2(end.x, end.z));
    float stepDist = cellSize * 0.3f;
    int steps      = static_cast<int>(dist / stepDist);

    vec3 direction = glm::normalize(end - start);

    for (int i = 1; i < steps; ++i)
    {
        vec3 checkPos = start + direction * (static_cast<float>(i) * stepDist);
        int idx       = GetIndexFromWorldPos(checkPos);

        if (idx == -1 or not nodes[idx].IsWalkable(ignoredGameObjects))
        {
            return false;
        }

        float t              = static_cast<float>(i) / steps;
        float expectedHeight = glm::mix(start.y, end.y, t);

        float actualHeight = nodes[idx].height;
        if (std::abs(actualHeight - expectedHeight) > (cellSize * 0.5f))
        {
            LOG_DEBUG << "false";
            return false;
        }
    }
    return true;
}
void GridNavigation::AddObstacle(IdType gameObjectId, Model& model, const glm::mat4& modelTransform, float agentRadius)
{
    auto worldAABB = model.transformBoundingBox(modelTransform).expanded(agentRadius);

    auto getX = [&](auto worldX) { return static_cast<int>(std::round((worldX - origin.x) / cellSize)); };
    auto getZ = [&](auto worldZ) { return static_cast<int>(std::round((worldZ - origin.z) / cellSize)); };

    auto startX = std::max(0, getX(worldAABB.min().x));
    auto endX   = std::min(width - 1, getX(worldAABB.max().x));
    auto startZ = std::max(0, getZ(worldAABB.min().z));
    auto endZ   = std::min(height - 1, getZ(worldAABB.max().z));

    struct MeshCollisionData
    {
        mat4 invTransform;
        BoundingBox localBox;
    };
    std::vector<MeshCollisionData> meshData;

    for (const auto& mesh : model.GetMeshes())
    {
        auto fullMeshTransform = modelTransform * mesh.GetMeshTransform();
        meshData.push_back({glm::inverse(fullMeshTransform), mesh.getBoundingBox().expanded(agentRadius)});
    }

    std::vector<int> hitIndices;
    for (int x = startX; x <= endX; ++x)
    {
        for (int z = startZ; z <= endZ; ++z)
        {
            auto cellWorldPos = GetWorldPosFromIndex(x, z);

            float r = cellSize * 0.5f;
            BoundingBox cellAABB(cellWorldPos - vec3(r), cellWorldPos + vec3(r));

            bool hit = false;
            for (const auto& data : meshData)
            {
                auto localCellBox = cellAABB.transformed(data.invTransform);
                if (data.localBox.intersects(localCellBox))
                {
                    hit = true;
                    break;
                }
            }

            if (hit)
            {
                hitIndices.push_back(z * width + x);
            }
        }
    }

    if (hitIndices.empty())
        return;

    std::unique_lock lk(nodesMutex);
    for (int idx : hitIndices)
    {
        AddObstacleToNodeIndexUnlocked(gameObjectId, idx);
    }
}
void GridNavigation::AddObstacle(IdType gameObjectId, Physics::IPhysicsApi& api, IdType currentRigidBodyId,
                                 const BoundingBox& worldBB, float agentHeight)
{
    if (width <= 0 or height <= 0)
        return;

    //    LOG_DEBUG << worldBB;
    auto getX = [&](auto worldX) { return static_cast<int>(std::floor((worldX - origin.x) / cellSize)); };
    auto getZ = [&](auto worldZ) { return static_cast<int>(std::floor((worldZ - origin.z) / cellSize)); };

    float xMin = std::min(worldBB.min().x, worldBB.max().x);
    float xMax = std::max(worldBB.min().x, worldBB.max().x);
    float zMin = std::min(worldBB.min().z, worldBB.max().z);
    float zMax = std::max(worldBB.min().z, worldBB.max().z);

    // 2. Oblicz indeksy
    int sX = getX(xMin);
    int eX = getX(xMax);
    int sZ = getZ(zMin);
    int eZ = getZ(zMax);

    // 3. Dodatkowe zabezpieczenie pętli
    int startX = std::clamp(std::min(sX, eX), 0, width - 1);
    int endX   = std::clamp(std::max(sX, eX), 0, width - 1);
    int startZ = std::clamp(std::min(sZ, eZ), 0, height - 1);
    int endZ   = std::clamp(std::max(sZ, eZ), 0, height - 1);

    struct CellQuery
    {
        int x;
        int z;
        int idx;
        float height;
    };
    std::vector<CellQuery> queries;
    queries.reserve(static_cast<size_t>(endX - startX + 1) * static_cast<size_t>(endZ - startZ + 1));

    {
        std::shared_lock lk(nodesMutex);
        for (int z = startZ; z <= endZ; ++z)
        {
            for (int x = startX; x <= endX; ++x)
            {
                int idx = z * width + x;
                queries.push_back({x, z, idx, nodes[idx].height});
            }
        }
    }

    vec3 halfExtents(cellSize * 0.5f, cellSize * 0.5f, cellSize * 0.5f);
    std::vector<int> hitIndices;

    for (const auto& q : queries)
    {
        auto cellPos = GetWorldPosFromIndex(q.x, q.z, q.height);
        vec3 testCenter(cellPos.x, cellPos.y, cellPos.z);

        // LOG_DEBUG << "test center " << testCenter << " halfExtents " << halfExtents;
        auto hitObjects = api.getObjectsInBox(testCenter, halfExtents);

        auto it = std::find(hitObjects.begin(), hitObjects.end(), currentRigidBodyId);
        if (it != hitObjects.end())
        {
            hitIndices.push_back(q.idx);
        }
    }

    if (hitIndices.empty())
        return;

    std::unique_lock lk(nodesMutex);
    for (int idx : hitIndices)
    {
        AddObstacleToNodeIndexUnlocked(gameObjectId, idx);
    }
}
bool GridNavigation::Raycast(const vec3& start, const vec3& end, const IgnoredGameObjects& ignoredGameObjects)
{
    std::shared_lock lk(nodesMutex);
    return HasLineOfSightUnlocked(start, end, ignoredGameObjects);
}
int GridNavigation::GetWidth() const
{
    return width;
}
int GridNavigation::GetHeight() const
{
    return height;
}
float GridNavigation::GetCellSize() const
{
    return cellSize;
}
const vec3& GridNavigation::GetOrigin() const
{
    return origin;
}
void GridNavigation::RemoveObstacle(IdType gameObjectId)
{
    std::unique_lock lk(nodesMutex);
    auto iter = affectedIdxByObjects.find(gameObjectId);

    if (iter != affectedIdxByObjects.end())
    {
        for (int idx : iter->second)
        {
            if (idx >= 0 and idx < static_cast<int>(nodes.size()))
            {
                nodes[idx].obstacles.erase(gameObjectId);
            }
        }
        affectedIdxByObjects.erase(iter);
    }
    else
    {
        for (auto& node : nodes)
        {
            node.obstacles.erase(gameObjectId);
        }
    }
}
}  // namespace GameEngine
