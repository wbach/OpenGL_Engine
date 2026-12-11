#pragma once
#include <Logger/Log.h>
#include <Types.h>

#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <vector>

#include "INavigationProvider.h"
#include "NavNode.h"

namespace GameEngine
{

class Model;
class ENGINE_API GridNavigation : public INavigationProvider
{
public:
    GridNavigation(const vec3&, int w, int h, float size);

    void BakeTerrain(IdType, const TerrainHeightGetter&, float maxClimbAngle) override;
    std::vector<vec3> CalculatePath(const vec3& startPos, const vec3& targetPos,
                                    const IgnoredGameObjects& excludeIndices = {}) override;
    void AddObstacle(IdType, const BoundingBox& box) override;
    void AddObstacle(IdType, Model&, const mat4&, float = 0.f) override;
    void AddObstacle(IdType, Physics::IPhysicsApi&, IdType, const BoundingBox& worldBB, float agentHeight) override;
    void RemoveObstacle(IdType) override;
    bool Raycast(const vec3&, const vec3&, const IgnoredGameObjects& = {}) override;

    bool IsWalkable(const vec3&, const IgnoredGameObjects& = {}) const;
    void InObstacleCountInNode(IdType, int x, int y);
    std::vector<NavNode> GetNodes() const;
    void ReadNodes(const std::function<void(const std::vector<NavNode>&)>&) const;
    int GetIndexFromWorldPos(const vec3&) const;
    std::vector<vec3> SmoothPath(const std::vector<vec3>& path, const IgnoredGameObjects& = {}) const;
    bool HasLineOfSight(const vec3& start, const vec3& end, const IgnoredGameObjects& = {}) const;

    int GetWidth() const;
    int GetHeight() const;
    float GetCellSize() const;
    const vec3& GetOrigin() const;

private:
    std::vector<vec3> CalculatePathImpl(const vec3& startPos, const vec3& targetPos,
                                        const IgnoredGameObjects& excludeIndices = {});
    struct SearchNodeState
    {
        uint32_t gCost{0};
        uint32_t hCost{0};
        int parent{-1};
        uint32_t seenGeneration{0};
        uint32_t closedGeneration{0};
    };

    struct OpenNode
    {
        uint32_t fCost;
        uint32_t hCost;
        int index;

        bool operator>(const OpenNode& other) const
        {
            if (fCost != other.fCost)
            {
                return fCost > other.fCost;
            }
            return hCost > other.hCost;
        }
    };

    struct SearchWorkspace
    {
        std::vector<SearchNodeState> searchState;
        std::vector<OpenNode> openHeapBuffer;
        uint32_t searchGeneration{0};
    };

    vec2ui WorldToGrid(const vec3&) const;
    int FindNearestWalkableIndex(int targetIdx, int startIdx, const IgnoredGameObjects& excludeGameObjectIds) const;
    std::vector<vec3> RetracePath(int startIdx, int endIdx, const std::vector<SearchNodeState>& searchState) const;
    uint32_t GetDistance(int ax, int ay, int bx, int by) const;
    vec3 GetWorldPosFromIndex(int x, int y, float worldHeight = 0.0f) const;
    bool HasLineOfSightUnlocked(const vec3& start, const vec3& end, const IgnoredGameObjects& = {}) const;
    void AddObstacleToNodeUnlocked(IdType gameObjectId, int x, int y);
    void AddObstacleToNodeIndexUnlocked(IdType gameObjectId, int idx);

private:
    std::vector<NavNode> nodes;
    int width, height;
    float cellSize;
    vec3 origin;

    std::unordered_map<IdType, std::vector<int>> affectedIdxByObjects;
    mutable std::shared_mutex nodesMutex;
    mutable std::mutex searchPoolMutex;
    mutable std::vector<std::unique_ptr<SearchWorkspace>> searchWorkspaces;
};
}  // namespace GameEngine
