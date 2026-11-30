#pragma once
#include <Logger/Log.h>
#include <Types.h>

#include <mutex>
#include <set>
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

    void BakeTerrain(const TerrainHeightGetter&, float maxClimbAngle) override;
    std::vector<vec3> CalculatePath(const vec3& startPos, const vec3& targetPos,
                                    const std::vector<int>& excludeIndices = {}) override;
    void AddObstacle(const BoundingBox& box) override;
    void AddObstacle(Model&, const mat4&, float = 0.f) override;
    std::vector<int> AddPhysicsObstacle(Physics::IPhysicsApi&, IdType, const BoundingBox& worldBB, float agentHeight) override;
    void RemovePhysicsObstacle(const std::vector<int>&) override;
    bool Raycast(const vec3&, const vec3&) override;

    bool IsWalkable(const vec3& position);
    void InObstacleCountInNode(int x, int y);
    const std::vector<NavNode>& GetNodes() const;
    int GetIndexFromWorldPos(const vec3&);
    std::vector<vec3> SmoothPath(const std::vector<vec3>& path);
    bool HasLineOfSight(const vec3& start, const vec3& end);

    int GetWidth() const;
    int GetHeight() const;
    float GetCellSize() const;
    const vec3& GetOrigin() const;

private:
    vec2ui WorldToGrid(const vec3&);
    std::vector<NavNode*> GetNeighbors(NavNode* node);
    std::vector<vec3> RetracePath(NavNode* startNode, NavNode* endNode);
    float GetDistance(NavNode* a, NavNode* b);
    vec3 GetWorldPosFromIndex(int x, int y, float worldHeight = 0.0f);

private:
    std::vector<NavNode> nodes;
    int width, height;
    float cellSize;
    vec3 origin;

    mutable std::mutex nodesMutex;
};
}  // namespace GameEngine
