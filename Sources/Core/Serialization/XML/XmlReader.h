#pragma once
#include <filesystem>

#include "Core/Serialization/TreeNode.h"
#include "EngineApi.h"

namespace Utils
{
class ENGINE_API XmlReader
{
public:
    bool Read(const std::filesystem::path&);
    bool ReadXml(std::string fileContent);
    TreeNode* Get();
    TreeNode* Get(const std::string& name, TreeNode* node = nullptr);

private:
    std::unique_ptr<TreeNode> root_;
};
}  // namespace Utils
