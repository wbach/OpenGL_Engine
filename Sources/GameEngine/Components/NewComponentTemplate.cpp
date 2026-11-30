#include "NewComponentTemplate.h"

#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

namespace GameEngine
{
namespace Components
{
// REGISTER_COMPONENT(NewComponentTemplate) // Uncoment when implementing

NewComponentTemplate::NewComponentTemplate(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
{
}
NewComponentTemplate::~NewComponentTemplate()
{
}
void NewComponentTemplate::CleanUp()
{
}
void NewComponentTemplate::Reload()
{
}
void NewComponentTemplate::ReqisterFunctions()
{
}
void NewComponentTemplate::read(const TreeNode&)
{
}
void NewComponentTemplate::write(TreeNode& node) const
{
}
}  // namespace Components
}  // namespace GameEngine
