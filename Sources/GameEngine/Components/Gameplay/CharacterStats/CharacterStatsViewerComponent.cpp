#include "CharacterStatsViewerComponent.h"

#include <Input/InputManager.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>
#include <Types.h>

#include <string>
#include <utility>

#include "GameEngine/Components/ComponentContext.h"
#include "GameEngine/Components/ComponentsReadFunctions.h"
#include "GameEngine/Components/Gameplay/CharacterStats/CharacterStatsComponent.h"
#include "GameEngine/Renderers/GUI/Button/Button.h"
#include "GameEngine/Renderers/GUI/ElementReader.h"
#include "GameEngine/Renderers/GUI/ElementWriter.h"
#include "GameEngine/Renderers/GUI/IElementFactory.h"
#include "GameEngine/Renderers/GUI/IGuiRenderer.h"
#include "GameEngine/Renderers/GUI/Layer/DefaultLayers.h"
#include "GameEngine/Renderers/GUI/Layout/HorizontalLayout.h"
#include "GameEngine/Renderers/GUI/Layout/VerticalLayout.h"
#include "GameEngine/Renderers/GUI/Manager.h"
#include "GameEngine/Renderers/GUI/Sprite/Sprite.h"
#include "GameEngine/Renderers/GUI/Text/MultiLineText.h"
#include "GameEngine/Renderers/GUI/Text/Text.h"
#include "GameEngine/Renderers/GUI/Transform.h"
#include "GameEngine/Renderers/GUI/Window/Window.h"
#include "GameEngine/Scene/Scene.hpp"
#include "Logger/Log.h"
#include "magic_enum/magic_enum.hpp"

namespace GameEngine
{
namespace CharacterParam
{
constexpr char GuildName[]        = "GUILD_NAME";
constexpr char LvlValue[]         = "LVL_VALUE";
constexpr char ExpValue[]         = "EXP_VALUE";
constexpr char NextLvlValue[]     = "NEXT_LVL_VALUE";
constexpr char SkillPointsValue[] = "SKILL_POINTS_VALUE";
constexpr char StrValue[]         = "STR_VALUE";
constexpr char DexValue[]         = "DEX_VALUE";
constexpr char ManaValue[]        = "MANA_VALUE";
constexpr char HpValue[]          = "HP_VALUE";
constexpr char RWeapon[]          = "R_WEAPON";
constexpr char RArrow[]           = "R_ARROW";
constexpr char RFire[]            = "R_FIRE";
constexpr char RMagic[]           = "R_MAGIC";
constexpr char OneHandValue[]     = "ONE_HAND_VALUE";
constexpr char TwoHandValue[]     = "TWO_HAND_VALUE";
constexpr char BowValue[]         = "BOW_VALUE";
constexpr char CrossbowValue[]    = "CROSSBOW_VALUE";
constexpr char MagicValue[]       = "MAGIC_VALUE";
constexpr char OpenLocks[]        = "OPEN_LOCKS";
constexpr char PickPocketing[]    = "PICK_POCKETING";
constexpr char SneakingValue[]    = "SNEAKING_VALUE";
constexpr char MeleDmgValue[]     = "MELEDMG_VALUE";
constexpr char RangeDmgValue[]    = "RANGEDMG_VALUE";
constexpr char MagicDmgValue[]    = "MAGICDMG_VALUE";
constexpr char AcrobaticsValue[]  = "ACROBATICS_VALUE";
}  // namespace CharacterParam
namespace
{
constexpr char GUI_FILE[]{"guiLayoutFile"};
constexpr char HUD_FILE[]{"hudFile"};
}  // namespace
namespace Components
{
REGISTER_COMPONENT(CharacterStatsViewerComponent)

CharacterStatsViewerComponent::CharacterStatsViewerComponent(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
    , keySubManager(componentContext.inputManager_)
{
}
CharacterStatsViewerComponent::~CharacterStatsViewerComponent()
{
}
void CharacterStatsViewerComponent::CleanUp()
{
    keySubManager.UnsubscribeKeys();
}
void CharacterStatsViewerComponent::Reload()
{
}
void CharacterStatsViewerComponent::ReqisterFunctions()
{
    RegisterFunction(FunctionType::Awake,
                     [this]()
                     {
                         characterStats = thisObject_.GetComponent<CharacterStatsComponent>();
                         initGui();
                     });

    RegisterFunction(FunctionType::OnStart,
                     [this]()
                     {
                         keySubManager = componentContext_.inputManager_.SubscribeOnKeyDown(Input::GameAction::CHARACTER_VIEW,
                                                                                            [this]()
                                                                                            {
                                                                                                if (not group)
                                                                                                    return;

                                                                                                if (group->isActive())
                                                                                                {
                                                                                                    hide();
                                                                                                }
                                                                                                else
                                                                                                {
                                                                                                    show();
                                                                                                }
                                                                                            });
                         keySubManager =
                             componentContext_.inputManager_.SubscribeOnKeyDown(KeyCodes::ESCAPE, [this]() { hide(); });
                     });

    RegisterFunction(FunctionType::Update,
                     [this]()
                     {
                         if (characterStats)
                         {
                             updateGuiStats();

                             if (hpValue)
                             {
                                 const auto& attributes     = characterStats->attributes;
                                 auto currentLifePercentage = attributes.currentLife / attributes.maxLife.getValue();
                                 const auto scale           = hpValue->getLocalScale();
                                 hpValue->setLocalScale(vec2{currentLifePercentage, scale.y});
                             }
                         }
                     });
}
void CharacterStatsViewerComponent::read(const TreeNode& input)
{
    ::Read(input.getChild(GUI_FILE), guiFile);
    ::Read(input.getChild(HUD_FILE), hudFile);
}
void CharacterStatsViewerComponent::write(TreeNode& node) const
{
    ::write(node.addChild(GUI_FILE), guiFile);
    ::write(node.addChild(HUD_FILE), hudFile);
}
void CharacterStatsViewerComponent::initGui()
{
    if (not characterStats)
    {
        LOG_WARN << "characterStats not found";
        return;
    }

    initStatsPanel();
    initHud();
}
void CharacterStatsViewerComponent::show()
{
    group->activate(true);

    componentContext_.inputManager_.SetReleativeMouseMode(false);
    componentContext_.inputManager_.ShowCursor(true);

    if (auto mainCamera = componentContext_.scene_.GetCameraManager().GetMainCamera())
    {
        mainCamera->Lock();
    }
}
void CharacterStatsViewerComponent::hide()
{
    group->activate(false);

    if (layer->isActive())
    {
        LOG_DEBUG << "Other elements in layer " << Layers::Panels << " are active";
        return;
    }

    componentContext_.inputManager_.SetReleativeMouseMode(true);
    componentContext_.inputManager_.ShowCursor(false);

    if (auto mainCamera = componentContext_.scene_.GetCameraManager().GetMainCamera())
    {
        mainCamera->Unlock();
    }
}
void CharacterStatsViewerComponent::updateGuiStats()
{
    if (not group or not group->isActive())
        return;

    if (auto iter = params.find(CharacterParam::GuildName); iter != params.end())
    {
        auto str = magic_enum::enum_name(characterStats->general.guild);
        iter->second->setText(std::string(str));
    }

    auto getRoundValueStr = []<typename T>(const T& value)
    {
        if constexpr (std::is_floating_point_v<T>)
        {
            return std::to_string(static_cast<int>(std::round(value)));
        }

        return std::to_string(value);
    };

    auto setValue = [&]<typename T>(const char* param, const T& value)
    {
        if (auto iter = params.find(param); iter != params.end())
        {
            iter->second->setText(getRoundValueStr(value));
        }
    };

    auto setValueMinMax = [&]<typename T, typename B>(const char* param, const T& min, const B& max)
    {
        if (auto iter = params.find(param); iter != params.end())
        {
            iter->second->setText(getRoundValueStr(min) + "/" + getRoundValueStr(max));
        }
    };

    // General
    setValue(CharacterParam::LvlValue, characterStats->general.level);
    setValue(CharacterParam::ExpValue, characterStats->general.exp);
    setValue(CharacterParam::NextLvlValue, characterStats->general.nextlvl);
    setValue(CharacterParam::SkillPointsValue, characterStats->general.skillPoints);

    auto& attributes = characterStats->attributes;
    setValue(CharacterParam::StrValue, attributes.str);
    setValue(CharacterParam::DexValue, attributes.dex);
    setValueMinMax(CharacterParam::ManaValue, attributes.currentMana, attributes.maxMana);
    setValueMinMax(CharacterParam::HpValue, attributes.currentLife, attributes.maxLife);

    // Protection
    setValue(CharacterParam::RWeapon, characterStats->protection.weapon);
    setValue(CharacterParam::RArrow, characterStats->protection.arrow);
    setValue(CharacterParam::RFire, characterStats->protection.fire);
    setValue(CharacterParam::RMagic, characterStats->protection.magic);

    // Fighting Skills
    setValue(CharacterParam::OneHandValue, characterStats->fightingSkills.oneHand);
    setValue(CharacterParam::TwoHandValue, characterStats->fightingSkills.twoHand);
    setValue(CharacterParam::BowValue, characterStats->fightingSkills.bow);
    setValue(CharacterParam::CrossbowValue, characterStats->fightingSkills.crossbow);
    setValue(CharacterParam::MagicValue, characterStats->fightingSkills.magic);

    // Thieving Skills
    setValue(CharacterParam::OpenLocks, characterStats->thievingSkills.openLocks);
    setValue(CharacterParam::PickPocketing, characterStats->thievingSkills.pickpocketing);
    setValue(CharacterParam::SneakingValue, characterStats->thievingSkills.sneaking);

    setValue(CharacterParam::MeleDmgValue, characterStats->offense.meleeDamage);
    setValue(CharacterParam::RangeDmgValue, characterStats->offense.rangedDamage);
    setValue(CharacterParam::MagicDmgValue, characterStats->offense.magicDamage);

    // Special Skills
    setValue(CharacterParam::AcrobaticsValue, characterStats->specialSkills.acrobatics);
}
void CharacterStatsViewerComponent::initStatsPanel()
{
    if (group)
    {
        LOG_DEBUG << "Already initialized";
        return;
    }

    GUI::ElementReader reader(componentContext_.guiManager_, componentContext_.guiElementFactory_);

    const auto& layerGroupName = GetTypeName();
    if (reader.read(guiFile, Layers::Panels, layerGroupName))
    {
        layer = componentContext_.guiManager_.getLayer(Layers::Panels);
        group = layer->getGroup(layerGroupName);

        if (auto exitButton = group->get<GUI::Button>("Exit"))
        {
            exitButton->setOnClick([this]() { hide(); });
        }

        if (group)
        {
            group->activate(false);
        }

        auto getParamTxt = [&](const std::string& label)
        {
            if (auto txt = group->get<GUI::Text>(label))
            {
                params.insert({label, txt});
            }
        };

        getParamTxt(CharacterParam::GuildName);
        getParamTxt(CharacterParam::LvlValue);
        getParamTxt(CharacterParam::ExpValue);
        getParamTxt(CharacterParam::NextLvlValue);
        getParamTxt(CharacterParam::SkillPointsValue);
        getParamTxt(CharacterParam::StrValue);
        getParamTxt(CharacterParam::DexValue);
        getParamTxt(CharacterParam::ManaValue);
        getParamTxt(CharacterParam::HpValue);
        getParamTxt(CharacterParam::RWeapon);
        getParamTxt(CharacterParam::RArrow);
        getParamTxt(CharacterParam::RFire);
        getParamTxt(CharacterParam::RMagic);
        getParamTxt(CharacterParam::OneHandValue);
        getParamTxt(CharacterParam::TwoHandValue);
        getParamTxt(CharacterParam::BowValue);
        getParamTxt(CharacterParam::CrossbowValue);
        getParamTxt(CharacterParam::MagicValue);
        getParamTxt(CharacterParam::OpenLocks);
        getParamTxt(CharacterParam::PickPocketing);
        getParamTxt(CharacterParam::SneakingValue);
        getParamTxt(CharacterParam::AcrobaticsValue);
        getParamTxt(CharacterParam::MeleDmgValue);
        getParamTxt(CharacterParam::RangeDmgValue);
        getParamTxt(CharacterParam::MagicDmgValue);
    }
    else
    {
        LOG_WARN << "Character viewer init gui error";
    }
}
void CharacterStatsViewerComponent::initHud()
{
    GUI::ElementReader reader(componentContext_.guiManager_, componentContext_.guiElementFactory_);

    const auto& layerGroupName = GetTypeName();
    if (reader.read(hudFile, Layers::Hud, layerGroupName))
    {
        auto layer = componentContext_.guiManager_.getLayer(Layers::Hud);
        auto group = layer->getGroup(layerGroupName);
        hpValue    = group->get<GUI::Sprite>("HpValue");
    }
}
}  // namespace Components
}  // namespace GameEngine
