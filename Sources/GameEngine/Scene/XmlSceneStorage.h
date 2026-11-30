#pragma once
#include "ISceneStorage.h"
#include <Serialization/TreeNodeWriteFunctions.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <optional>

namespace GameEngine
{
class Scene;
class XmlSceneStorage : public ISceneStorage
{
public:
    XmlSceneStorage(Scene&);
    ~XmlSceneStorage() override;

    void store() override;
    void restore() override;

private:
    Scene& scene_;
    std::optional<TreeNode> rootNode_;
};
}  // namespace GameEngine
