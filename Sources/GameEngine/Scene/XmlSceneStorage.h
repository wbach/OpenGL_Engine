#pragma once
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include <optional>

#include "ISceneStorage.h"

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
