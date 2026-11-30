#include "SpotLightComponent.h"

#include <Logger/Log.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include "GameEngine/Components/ComponentCore.h"
#include "GameEngine/Components/ComponentType.h"
#include "GameEngine/Components/ComponentsReadFunctions.h"

namespace GameEngine
{
namespace Components
{
namespace
{
constexpr char CSTR_DIRECTION[]    = "direction";
constexpr char CSTR_COLOR[]        = "color";
constexpr char CSTR_INTENSITY[]    = "intensity";
constexpr char CSTR_RANGE[]        = "range";
constexpr char CSTR_FALLOFF_EXP[]  = "falloffExponent";
constexpr char CSTR_INNER_CUTOFF[] = "innerCutoff";
constexpr char CSTR_OUTER_CUTOFF[] = "outerCutoff";
}  // namespace

REGISTER_COMPONENT(SpotLightComponent)

SpotLightComponent::SpotLightComponent(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
    , color(Color(1.0f, 1.0f, 1.0f))
    , intensity(1.0f)
    , direction(vec3(0.0f, -1.0f, 0.0f))
    , range(10.0f)
    , falloffExponent(2.0f)  // smooth quadratic
    , innerCutoff(std::cos(glm::radians(20.0f)))
    , outerCutoff(std::cos(glm::radians(30.0f)))
{
}

void SpotLightComponent::ReqisterFunctions()
{
}

void SpotLightComponent::CleanUp()
{
}

void SpotLightComponent::Reload()
{
}

void SpotLightComponent::read(const TreeNode& node)
{
    ::Read(node.getChild(CSTR_COLOR), color);
    ::Read(node.getChild(CSTR_INTENSITY), intensity);
    ::Read(node.getChild(CSTR_DIRECTION), direction);
    ::Read(node.getChild(CSTR_RANGE), range);
    ::Read(node.getChild(CSTR_FALLOFF_EXP), falloffExponent);
    ::Read(node.getChild(CSTR_INNER_CUTOFF), innerCutoff);
    ::Read(node.getChild(CSTR_OUTER_CUTOFF), outerCutoff);
}

void SpotLightComponent::write(TreeNode& node) const
{
    ::write(node.addChild(CSTR_COLOR), color.value);
    ::write(node.addChild(CSTR_INTENSITY), intensity);
    ::write(node.addChild(CSTR_DIRECTION), direction);
    ::write(node.addChild(CSTR_RANGE), range);
    ::write(node.addChild(CSTR_FALLOFF_EXP), falloffExponent);
    ::write(node.addChild(CSTR_INNER_CUTOFF), innerCutoff);
    ::write(node.addChild(CSTR_OUTER_CUTOFF), outerCutoff);
}

}  // namespace Components
}  // namespace GameEngine
