#include "TerrainToolPanel.h"

#include <GameEngine/Components/ComponentController.h>
#include <GameEngine/Components/Renderer/Terrain/TerrainRendererComponent.h>
#include <GameEngine/Components/Renderer/Terrain/TerrainTexturesTypes.h>
#include <GameEngine/DebugTools/Painter/CircleBrush.h>
#include <GameEngine/DebugTools/Painter/HeightPainter.h>
#include <GameEngine/DebugTools/Painter/Interpolation.h>
#include <GameEngine/DebugTools/Painter/Painter.h>
#include <GameEngine/DebugTools/Painter/PlantPainter.h>
#include <GameEngine/DebugTools/Painter/TerrainHeightGenerator.h>
#include <GameEngine/DebugTools/Painter/TexturePainter.h>
#include <GameEngine/Engine/EngineContext.h>
#include <GameEngine/Resources/File.h>
#include <GameEngine/Resources/Models/Material.h>
#include <GameEngine/Resources/Models/Primitive.h>
#include <GameEngine/Resources/Textures/GeneralTexture.h>
#include <GameEngine/Resources/Textures/HeightMap.h>
#include <Logger/Log.h>
#include <Types.h>
#include <Containers/Variant.h>
#include <wx/busyinfo.h>
#include <wx/collpane.h>
#include <wx/colordlg.h>
#include <wx/combobox.h>
#include <wx/gdicmn.h>
#include <wx/log.h>
#include <wx/popupwin.h>
#include <wx/simplebook.h>
#include <wx/splitter.h>
#include <wx/textctrl.h>
#include <wx/wrapsizer.h>

#include <GameEngine/Components/Renderer/Entity/RendererComponent.hpp>
#include <GameEngine/Scene/Scene.hpp>
#include <algorithm>
#include <limits>
#include <magic_enum/magic_enum.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "DebugTools/Painter/FlattenHeightPainter.h"
#include "DebugTools/Painter/SlopeHeightPainter.h"
#include "DebugTools/Painter/SmoothingHeightPainter.h"
#include "Input/KeyCodes.h"
#include "Renderers/DebugElements/DebugRenderer.h"
#include "TerrainSelectionDialog.h"
#include "TextureButton.h"
#include "TexturePickerPopup.h"
#include "WxEditor/Commands/HeightPainterCommand.h"
#include "WxEditor/Commands/MultipleBlendmapPainterCommand.h"
#include "WxEditor/Commands/MultipleHeightPainterCommand.h"
#include "WxEditor/Commands/PlantPainterCommand.h"
#include "WxEditor/Commands/TextureCommandEntry.h"
#include "WxEditor/Commands/UndoManager.h"
#include "WxEditor/ProjectManager.h"
#include "WxEditor/WxHelpers/EditorUitls.h"
#include "WxEditor/WxHelpers/LoadingDialog.h"
#include "WxEditor/WxHelpers/WxClientData.h"

namespace
{
enum class BrushTypes
{
    Circle
};

enum class GenerateTerrainTarget
{
    newTerrain,
    forAllTerrains
};

using TerrainObjectClientData = WxClientData<std::variant<GenerateTerrainTarget, IdType>>;

float getFloatFromCtrl(wxTextCtrl* ctrl)
{
    try
    {
        return ctrl ? std::stof(ctrl->GetValue().ToStdString()) : 0.f;
    }
    catch (...)
    {
        LOG_WARN << "getStrength parse error";
    }
    return 0.f;
};

GameEngine::WorldSpaceBrushRadius getRadius(wxTextCtrl* brushSizeCtrl)
{
    if (not brushSizeCtrl)
        return GameEngine::WorldSpaceBrushRadius{1.f};

    try
    {
        return GameEngine::WorldSpaceBrushRadius{std::stof(brushSizeCtrl->GetValue().ToStdString())};
    }
    catch (...)
    {
        LOG_WARN << "getStrength parse error";
    }
    return GameEngine::WorldSpaceBrushRadius{1.f};
};

GameEngine::InterpolationType getInterpolation(wxComboBox* interpolationBox)
{
    if (auto value = magic_enum::enum_cast<GameEngine::InterpolationType>(interpolationBox->GetValue().ToStdString()))
    {
        return *value;
    }
    else
    {
        LOG_WARN << "StepInterpolation parse error";
    }

    return GameEngine::InterpolationType::Smooth;
};

GameEngine::TerrainPainter::Dependencies GetPainterDependencies(GameEngine::Scene& scene)
{
    auto engineContext = scene.getEngineContext();
    if (not engineContext)
        throw std::runtime_error("Scene not init. engineContext is null");
    auto camera = scene.GetCameraManager().GetMainCamera();
    return GameEngine::TerrainPainter::Dependencies{engineContext->GetInputManager(), engineContext->GetThreadSync(), *camera,
                                                    scene.getComponentController()};
}

GameEngine::PlantPainter::Dependencies GetPlantPainterDependencies(GameEngine::Scene& scene)
{
    auto engineContext = scene.getEngineContext();
    if (not engineContext)
        throw std::runtime_error("Scene not init. engineContext is null");

    auto camera = scene.GetCameraManager().GetMainCamera();
    return GameEngine::PlantPainter::Dependencies{engineContext->GetInputManager(), engineContext->GetThreadSync(), *camera,
                                                  scene.getComponentController(), scene};
}

template <typename EnumType>
wxComboBox* CreateEnumComboBox(wxWindow* parent, wxSizer* sizer, const std::string& label, EnumType defaultValue,
                               std::function<void()> onChangeCallback)
{
    // 1 Zbierz nazwy enumow do wxArrayString
    wxArrayString items;
    for (const auto& name : magic_enum::enum_names<EnumType>())
    {
        items.Add(std::string(name));
    }

    // 2 Domyslna wartosc
    std::string defaultName = std::string(magic_enum::enum_name(defaultValue));

    // 3 Stworz statyczny box i combo box
    auto* box   = new wxStaticBoxSizer(wxVERTICAL, parent, label);
    auto* combo = new wxComboBox(parent, wxID_ANY, defaultName, wxDefaultPosition, wxDefaultSize, items, wxCB_READONLY);

    box->Add(combo, 0, wxEXPAND | wxALL, 5);
    sizer->Add(box, 0, wxEXPAND | wxALL, 5);

    // 4 Podlacz callback
    combo->Bind(wxEVT_COMBOBOX, [onChangeCallback](const auto&) { onChangeCallback(); });

    return combo;
}

template <typename T>
wxTextCtrl* CreateSlider(wxWindow* parent, wxSizer* sizer, const std::string& label, T minValue, T maxValue, T defaultValue,
                         std::function<void(T)> onValueChanged = nullptr, int sliderResolution = 100)
{
    static_assert(std::is_arithmetic_v<T>, "CreateSlider requires arithmetic type");

    // 1 Statyczny box
    auto* box = new wxStaticBoxSizer(wxVERTICAL, parent, label);

    // 2 Slider
    int sliderValue;
    if constexpr (std::is_floating_point_v<T>)
    {
        sliderValue = static_cast<int>((defaultValue - minValue) / (maxValue - minValue) * sliderResolution);
    }
    else
    {
        sliderValue      = static_cast<int>(defaultValue - minValue);
        sliderResolution = static_cast<int>(maxValue - minValue);
    }

    auto* slider = new wxSlider(parent, wxID_ANY, sliderValue, 0, sliderResolution);

    // 3 TextCtrl z formatowaniem
    std::string textValue;
    if constexpr (std::is_integral_v<T>)
    {
        textValue = std::to_string(defaultValue);
    }
    else
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.2f", static_cast<double>(defaultValue));
        textValue = buf;
    }

    auto* text = new wxTextCtrl(parent, wxID_ANY, textValue, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);

    // 4 Poziomy sizer
    auto* hsizer = new wxBoxSizer(wxHORIZONTAL);
    hsizer->Add(slider, 1, wxEXPAND | wxRIGHT, 5);
    hsizer->Add(text, 0, wxALIGN_CENTER_VERTICAL);

    box->Add(hsizer, 0, wxEXPAND | wxALL, 5);
    sizer->Add(box, 0, wxEXPAND | wxALL, 5);

    // 5 Synchronizacja slider -> text
    slider->Bind(wxEVT_SLIDER,
                 [slider, text, minValue, maxValue, sliderResolution, onValueChanged](const auto&)
                 {
                     T val;
                     if constexpr (std::is_floating_point_v<T>)
                     {
                         val = minValue + static_cast<T>(slider->GetValue()) / sliderResolution * (maxValue - minValue);
                         text->ChangeValue(wxString::Format("%.2f", static_cast<double>(val)));
                     }
                     else
                     {
                         val = static_cast<T>(slider->GetValue()) + minValue;
                         text->ChangeValue(wxString::Format("%d", static_cast<int>(val)));
                     }
                     if (onValueChanged)
                         onValueChanged(val);
                 });

    // 6 Synchronizacja text -> slider (Enter)
    text->Bind(wxEVT_TEXT_ENTER,
               [slider, minValue, maxValue, sliderResolution, onValueChanged](wxCommandEvent& evt)
               {
                   T val{};
                   bool valid = false;

                   if constexpr (std::is_integral_v<T>)
                   {
                       long tmp;
                       valid = evt.GetString().ToLong(&tmp);
                       if (valid)
                           val = static_cast<T>(std::clamp(tmp, static_cast<long>(minValue), static_cast<long>(maxValue)));
                   }
                   else
                   {
                       double tmp;
                       valid = evt.GetString().ToDouble(&tmp);
                       if (valid)
                           val = static_cast<T>(std::clamp(static_cast<T>(tmp), minValue, maxValue));
                   }

                   if (valid)
                   {
                       int sliderPos;
                       if constexpr (std::is_floating_point_v<T>)
                       {
                           sliderPos = static_cast<int>((val - minValue) / (maxValue - minValue) * sliderResolution);
                       }
                       else
                       {
                           sliderPos = static_cast<int>(val - minValue);
                       }

                       if (slider->GetValue() != sliderPos)
                       {
                           slider->SetValue(sliderPos);
                           if (onValueChanged)
                               onValueChanged(val);
                       }
                   }
               });

    return text;
}

ColorPickerResult* CreateColorPickerWithRandomness(wxWindow* parent, wxSizer* sizer, const std::string& label,
                                                   wxColour defaultColor                      = wxColour(255, 255, 255),
                                                   std::function<void()> onUpdatePainterParam = nullptr)
{
    // --- Box ---
    auto* box = new wxStaticBoxSizer(wxVERTICAL, parent, label);

    // --- Siatka 3x4 (R/G/B + slider + value + randomness) ---
    auto* grid = new wxFlexGridSizer(3, 4, 5, 5);
    grid->AddGrowableCol(1, 1);

    const char* channelNames[] = {"R", "G", "B"};

    std::array<int, 3> rgb = {
#if wxCHECK_VERSION(3, 1, 0)
        static_cast<int>(defaultColor.GetRed()),
        static_cast<int>(defaultColor.GetGreen()),
        static_cast<int>(defaultColor.GetBlue())
#else
        static_cast<int>((defaultColor.GetRGB() >> 16) & 0xFF),
        static_cast<int>((defaultColor.GetRGB() >> 8) & 0xFF),
        static_cast<int>(defaultColor.GetRGB() & 0xFF)
#endif
    };

    std::array<wxSlider*, 3> sliders;
    std::array<wxTextCtrl*, 3> texts;
    std::array<wxTextCtrl*, 3> randomnessFields;

    for (int i = 0; i < 3; ++i)
    {
        auto* lbl    = new wxStaticText(parent, wxID_ANY, channelNames[i]);
        auto* slider = new wxSlider(parent, wxID_ANY, rgb[i], 0, 255);
        sliders[i]   = slider;

        auto* txt =
            new wxTextCtrl(parent, wxID_ANY, std::to_string(rgb[i]), wxDefaultPosition, wxSize(45, -1), wxTE_PROCESS_ENTER);
        texts[i] = txt;

        auto* randTxt       = new wxTextCtrl(parent, wxID_ANY, "0.0", wxDefaultPosition, wxSize(45, -1), wxTE_PROCESS_ENTER);
        randomnessFields[i] = randTxt;
        randTxt->Bind(wxEVT_TEXT_ENTER,
                      [=](wxCommandEvent& e)
                      {
                          double v = 0.0;
                          if (!randTxt->GetValue().ToDouble(&v))
                              v = 0.0;
                          v = std::clamp(v, 0.0, 1.0);
                          randTxt->ChangeValue(wxString::Format("%.2f", v));
                          if (onUpdatePainterParam)
                              onUpdatePainterParam();
                      });

        grid->Add(lbl, 0, wxALIGN_CENTER_VERTICAL);
        grid->Add(slider, 1, wxEXPAND);
        grid->Add(txt, 0, wxALIGN_CENTER_VERTICAL);
        grid->Add(randTxt, 0, wxALIGN_CENTER_VERTICAL);
    }

    // --- Panel podglądu i przycisk po prawej ---
    auto* colorPanel = new wxPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(50, 25));
    colorPanel->SetBackgroundColour(defaultColor);

    auto* colorBtn = new wxButton(parent, wxID_ANY, "Wybierz...");

    auto* hSizer = new wxBoxSizer(wxHORIZONTAL);
    hSizer->Add(grid, 1, wxEXPAND | wxRIGHT, 10);

    auto* rightCol = new wxBoxSizer(wxVERTICAL);
    rightCol->Add(colorPanel, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 5);
    rightCol->Add(colorBtn, 0, wxALIGN_CENTER_HORIZONTAL);

    hSizer->Add(rightCol, 0, wxALIGN_CENTER_VERTICAL);

    box->Add(hSizer, 0, wxEXPAND | wxALL, 5);
    sizer->Add(box, 0, wxEXPAND | wxALL, 5);

    // --- Logika aktualizacji koloru ---
    auto updateColor = [=]()
    {
        wxColour col(sliders[0]->GetValue(), sliders[1]->GetValue(), sliders[2]->GetValue());
        colorPanel->SetBackgroundColour(col);
        colorPanel->Refresh();

        if (onUpdatePainterParam)
            onUpdatePainterParam();
    };

    auto updateRandomness = [=]()
    {
        for (int i = 0; i < 3; ++i)
        {
            double v = 0.0;
            randomnessFields[i]->GetValue().ToDouble(&v);
            v = std::clamp(v, 0.0, 1.0);
            randomnessFields[i]->ChangeValue(wxString::Format("%.2f", v));
        }

        if (onUpdatePainterParam)
            onUpdatePainterParam();
    };

    // --- Powiązania zdarzeń ---
    for (int i = 0; i < 3; ++i)
    {
        // Slider -> Text + update color
        sliders[i]->Bind(wxEVT_SLIDER,
                         [=](wxCommandEvent&)
                         {
                             texts[i]->ChangeValue(std::to_string(sliders[i]->GetValue()));
                             updateColor();
                         });

        // Text -> Slider + update color
        texts[i]->Bind(wxEVT_TEXT_ENTER,
                       [=](wxCommandEvent& evt)
                       {
                           long val;
                           if (evt.GetString().ToLong(&val))
                           {
                               val = std::clamp(val, 0L, 255L);
                               sliders[i]->SetValue(static_cast<int>(val));
                               updateColor();
                           }
                       });

        // Randomness -> updateRandomness
        randomnessFields[i]->Bind(wxEVT_TEXT_ENTER, [=](wxCommandEvent&) { updateRandomness(); });
    }

    // --- Dialog wyboru koloru ---
    colorBtn->Bind(wxEVT_BUTTON,
                   [=](wxCommandEvent&)
                   {
                       wxColourData data;
                       data.SetColour(wxColour(sliders[0]->GetValue(), sliders[1]->GetValue(), sliders[2]->GetValue()));
                       data.SetChooseFull(true);

                       wxColourDialog dlg(parent, &data);
                       if (dlg.ShowModal() == wxID_OK)
                       {
                           wxColour newCol = dlg.GetColourData().GetColour();

#if wxCHECK_VERSION(3, 1, 0)
                           int r = newCol.GetRed();
                           int g = newCol.GetGreen();
                           int b = newCol.GetBlue();
#else
                           unsigned long packed = newCol.GetRGB();
                           int r = (packed >> 16) & 0xFF;
                           int g = (packed >> 8) & 0xFF;
                           int b = packed & 0xFF;
#endif

                           sliders[0]->SetValue(r);
                           sliders[1]->SetValue(g);
                           sliders[2]->SetValue(b);

                           texts[0]->ChangeValue(std::to_string(r));
                           texts[1]->ChangeValue(std::to_string(g));
                           texts[2]->ChangeValue(std::to_string(b));

                           updateColor();
                       }
                   });

    auto* result            = new ColorPickerResult();
    result->colorPreview    = colorPanel;
    result->randomnessTexts = randomnessFields;
    result->currentColor    = defaultColor;
    return result;
}
}  // namespace

// clang-format off
wxBEGIN_EVENT_TABLE(TerrainToolPanel, wxPanel)
    EVT_BUTTON(wxID_CLOSE, TerrainToolPanel::OnClose)
wxEND_EVENT_TABLE()

TerrainToolPanel::TerrainToolPanel(wxWindow* parent, GameEngine::Scene& scene, int width)
    : wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxSize(width, -1), wxBORDER_NONE | wxTAB_TRAVERSAL | wxSTAY_ON_TOP )
    , scene{scene}
// clang-format on
{
    BuildUI();

    SetScrollRate(5, 5);

    Layout();
    FitInside();

    sceneEventSubId = scene.SubscribeForSceneEvent(
        [this](const auto& event)
        { std::visit(visitor{[this](const auto& e) { this->CallAfter([this, e] { ProcessEvent(e); }); }}, event); });

    auto engineContext = scene.getEngineContext();

    escapeSubId = engineContext->GetInputManager().SubscribeOnKeyDown(KeyCodes::ESCAPE,
                                                                      [this]()
                                                                      {
                                                                          if (painterFields.terrainPainter_)
                                                                          {
                                                                              DisablePainter();
                                                                          }
                                                                      });
}

TerrainToolPanel::~TerrainToolPanel()
{
    if (sceneEventSubId)
    {
        scene.UnSubscribeForSceneEvent(*sceneEventSubId);
        sceneEventSubId.reset();
    }

    if (escapeSubId)
    {
        auto engineContext = scene.getEngineContext();
        engineContext->GetInputManager().Unsubscribe(*escapeSubId);
        escapeSubId.reset();
    }
}

void TerrainToolPanel::Cleanup()
{
    if (sceneEventSubId)
    {
        DisablePainter();
        scene.UnSubscribeForSceneEvent(*sceneEventSubId);
        sceneEventSubId.reset();
    }
}

void TerrainToolPanel::SelectedPainterTexture(wxMouseEvent& event)
{
    auto getTerrainComponent = [this](int id) -> GameEngine::Components::TerrainRendererComponent*
    {
        auto terrains = scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
        auto goId     = static_cast<IdType>(id);

        auto iter = std::find_if(terrains.begin(), terrains.end(),
                                 [goId](const auto& tc) { return tc->getParentGameObject().GetId() == goId; });

        if (iter != terrains.end())
        {
            return (*iter);
        }

        return nullptr;
    };
    auto onSelect = [this](const GameEngine::File& file)
    {
        painterFields.texturePainterFields.selectedTextureButton->SetBitmap(file);
        painterFields.texturePainterFields.selectedTextureFile = file;
        OnUpdatePainterParam();
    };

    auto onAdd = [this]()
    {
        if (auto maybeFileSelected = painterFields.texturePainterFields.selectedTextureButton->SelectFileDialog())
        {
            SetToolTip(maybeFileSelected->GetBaseName());
            auto& selectedFile = painterFields.texturePainterFields.selectedTextureFile;
            selectedFile       = maybeFileSelected;

            painterFields.texturePainterFields.selectedTextureButton->SetBitmap(*selectedFile);

            auto& textures = painterFields.texturePainterFields.textures;
            if (std::find(textures.begin(), textures.end(), selectedFile) == textures.end())
                textures.push_back(*selectedFile);
            OnUpdatePainterParam();
        }
    };

    auto onChange =
        [this, getTerrainComponent, onSelect](const std::optional<GameEngine::File>& oldFile, const GameEngine::File& newFile)
    {
        auto isAnyTerrainUseTexture = [this](const GameEngine::File& file)
        {
            auto terrains =
                scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();

            auto iter = std::find_if(terrains.begin(), terrains.end(),
                                     [&](auto componentPtr)
                                     {
                                         const auto& textures = componentPtr->GetTextures();

                                         for (const auto& [type, texture] : textures)
                                         {
                                             if (GameEngine::isPaintAbleTexture(type))
                                             {
                                                 if (auto gt = dynamic_cast<GameEngine::GeneralTexture*>(texture))
                                                 {
                                                     if (gt->GetFile() == file)
                                                         return true;
                                                 }
                                             }
                                         }

                                         return false;
                                     });

            return (iter != terrains.end());
        };

        if (not oldFile or not isAnyTerrainUseTexture(*oldFile))
        {
            onSelect(newFile);
            return;
        }

        TerrainSelectionDialog dlg(this, scene.getComponentController(),
                                   "Texture is used in some terrains. What change do you want to do?");
        if (dlg.ShowModal() == wxID_OK)
        {
            auto selection = dlg.GetChoice()->GetSelection();
            auto* data     = dynamic_cast<WxClientData<int>*>(dlg.GetChoice()->GetClientObject(selection));
            if (data)
            {
                auto terrains =
                    scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
                int value = data->GetValue();

                if (value == -1)
                {
                    for (auto& terrain : terrains)
                    {
                        terrain->ChangeTexture(*oldFile, newFile);
                    }
                }
                else
                {
                    if (auto component = getTerrainComponent(value))
                    {
                        component->ChangeTexture(*oldFile, newFile);
                    }
                }
            }
            onSelect(newFile);
        }
    };

    auto onRemove = [this](const GameEngine::File& file)
    {
        auto& textures = painterFields.texturePainterFields.textures;
        auto iter      = std::find(textures.begin(), textures.end(), file);
        if (iter != textures.end())
        {
            textures.erase(iter);
        }

        painterFields.texturePainterFields.selectedTextureButton->Reset();
        painterFields.texturePainterFields.selectedTextureFile.reset();
        DisablePainter();

        TerrainSelectionDialog dlg(this, scene.getComponentController(), "Do you wanna remove this texture from terrain?");
        if (dlg.ShowModal() == wxID_OK)
        {
            auto selection = dlg.GetChoice()->GetSelection();
            auto* data     = dynamic_cast<WxClientData<int>*>(dlg.GetChoice()->GetClientObject(selection));
            if (data)
            {
                auto terrains =
                    scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
                int value = data->GetValue();
                if (value == -1)
                {
                    for (auto terrain : terrains)
                    {
                        terrain->RemoveTexture(file);
                    }
                }
                else
                {
                    auto goId = static_cast<IdType>(value);

                    auto iter = std::find_if(terrains.begin(), terrains.end(),
                                             [goId](const auto& tc) { return tc->getParentGameObject().GetId() == goId; });

                    if (iter != terrains.end())
                    {
                        (**iter).RemoveTexture(file);
                    }
                    else
                    {
                        wxLogMessage(("Something goes wrong. go with not found! GoId : " + std::to_string(goId)).c_str());
                    }
                }
            }
        }
    };

    std::vector<TexturePickerPopup::TexureInfo> textures;
    for (const auto& texture : painterFields.texturePainterFields.textures)
    {
        textures.push_back(TexturePickerPopup::TexureInfo{.file = texture});
    }

    auto getObjectNameWithId = [](const GameEngine::GameObject& go)
    { return go.GetName() + " (Id: " + std::to_string(go.GetId()) + ")"; };

    auto terrains = scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
    for (const auto& terrain : terrains)
    {
        for (const auto& [type, texture] : terrain->GetTextures())
        {
            if (GameEngine::isPaintAbleTexture(type) and texture->GetFile())
            {
                std::visit(visitor{[&](GameEngine::File& file)
                                   {
                                       auto iter = std::find_if(textures.begin(), textures.end(),
                                                                [t = file](const auto& info)
                                                                { return info.file.GetAbsolutePath() == t.GetAbsolutePath(); });

                                       if (iter != textures.end())
                                       {
                                           iter->usedIn.push_back(getObjectNameWithId(terrain->GetParentGameObject()));
                                       }
                                       else
                                       {
                                           textures.push_back(TexturePickerPopup::TexureInfo{
                                               .file = file, .usedIn = {getObjectNameWithId(terrain->GetParentGameObject())}});
                                       }
                                   },
                                   [](auto&) { LOG_DEBUG << "File type not supported"; }},
                           *texture->GetFile());
            }
        }
    }

    auto popup = new TexturePickerPopup(this, textures, onSelect, onAdd, onChange, onRemove);

    popup->Position(wxGetMousePosition(), wxSize(0, 0));
    popup->Popup();
}

void TerrainToolPanel::BuildUI()
{
    auto* mainSizer   = new wxBoxSizer(wxVERTICAL);
    auto* headerSizer = new wxBoxSizer(wxHORIZONTAL);

    wxStaticText* title = new wxStaticText(this, wxID_ANY, "Terrain Tools");
    headerSizer->Add(title, 0, wxALIGN_CENTER_VERTICAL | wxALL, 2);

    // Rozpycha przycisk w prawa strone
    headerSizer->AddStretchSpacer();

    wxButton* closeBtn = new wxButton(this, wxID_CLOSE, "X", wxDefaultPosition, wxSize(40, 20));
    headerSizer->Add(closeBtn, 0, wxALL, 2);

    mainSizer->Add(headerSizer, 0, wxEXPAND);

    // Ramka generatora
    BuildTerrainGeneratorUI(mainSizer);
    BuildTerrainPainterUI(mainSizer);
    // BuildPlantPainterUI

    SetSizerAndFit(mainSizer);

    Layout();
    FitInside();
}

void TerrainToolPanel::BuildTerrainGeneratorUI(wxSizer* parentSizer)
{
    auto* collapsible =
        new wxCollapsiblePane(this, wxID_ANY, "Terrain Generator", wxDefaultPosition, wxDefaultSize, wxCP_DEFAULT_STYLE);

    wxWindow* pane  = collapsible->GetPane();
    auto* paneSizer = new wxBoxSizer(wxVERTICAL);

    // GameObjectId
    generatorFields.gameObjectIdCtrl = new wxChoice(pane, wxID_ANY);

    RefillTerrainObjectsCtrl();

    // generatorFields.gameObjectIdCtrl = new wxTextCtrl(pane, wxID_ANY, "---");
    auto* goSizer = new wxStaticBoxSizer(wxVERTICAL, pane, "GameObject");
    goSizer->Add(generatorFields.gameObjectIdCtrl, 0, wxEXPAND | wxALL, 5);
    paneSizer->Add(goSizer, 0, wxEXPAND | wxALL, 5);

    // Sekcja Bias / Octaves w jednej linii
    auto* noiseRowSizer = new wxStaticBoxSizer(wxHORIZONTAL, pane, "Noise Settings");

    // Bias
    noiseRowSizer->Add(new wxStaticText(pane, wxID_ANY, "Bias:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 5);
    generatorFields.biasCtrl = new wxTextCtrl(pane, wxID_ANY, "2.0", wxDefaultPosition, wxSize(50, -1));
    noiseRowSizer->Add(generatorFields.biasCtrl, 0, wxRIGHT, 10);

    // Octaves
    noiseRowSizer->Add(new wxStaticText(pane, wxID_ANY, "Octaves:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 5);
    generatorFields.octavesCtrl = new wxTextCtrl(pane, wxID_ANY, "9", wxDefaultPosition, wxSize(50, -1));
    noiseRowSizer->Add(generatorFields.octavesCtrl, 0, wxRIGHT, 5);

    paneSizer->Add(noiseRowSizer, 0, wxEXPAND | wxALL, 5);

    // Width w osobnej linii, jako ComboBox
    auto* widthSizer = new wxStaticBoxSizer(wxHORIZONTAL, pane, "Heightmap Resolution");
    widthSizer->Add(new wxStaticText(pane, wxID_ANY, "Width:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 5);

    wxArrayString widthChoices;
    widthChoices.Add("256");
    widthChoices.Add("512");
    widthChoices.Add("1024");
    widthChoices.Add("2048");
    widthChoices.Add("4096");

    generatorFields.widthCtrl =
        new wxComboBox(pane, wxID_ANY, "512", wxDefaultPosition, wxDefaultSize, widthChoices, wxCB_READONLY);
    widthSizer->Add(generatorFields.widthCtrl, 1, wxEXPAND | wxRIGHT, 5);

    paneSizer->Add(widthSizer, 0, wxEXPAND | wxALL, 5);

    // Buttons
    wxButton* btnSameSeed = new wxButton(pane, wxID_ANY, "Generate with the same seed");
    btnSameSeed->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { GenerateTerrain(false); });
    paneSizer->Add(btnSameSeed, 0, wxEXPAND | wxALL, 5);

    wxButton* btnNewSeed = new wxButton(pane, wxID_ANY, "Generate terrain with new seed");
    btnNewSeed->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { GenerateTerrain(true); });
    paneSizer->Add(btnNewSeed, 0, wxEXPAND | wxALL, 5);

    wxButton* btnImportFromMesh = new wxButton(pane, wxID_ANY, "Import from mesh");
    btnImportFromMesh->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ImportFromMesh(); });
    paneSizer->Add(btnImportFromMesh, 0, wxEXPAND | wxALL, 5);

    pane->SetSizer(paneSizer);
    parentSizer->Add(collapsible, 0, wxEXPAND | wxALL, 5);

    collapsible->Collapse(false);

    collapsible->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED,
                      [this](wxCollapsiblePaneEvent&)
                      {
                          Layout();
                          FitInside();
                          if (GetParent())
                              GetParent()->Layout();
                      });
}

void TerrainToolPanel::BuildTerrainPainterUI(wxSizer* parentSizer)
{
    // === Collapsible Pane ===
    auto* collapsible =
        new wxCollapsiblePane(this, wxID_ANY, "Terrain Painter", wxDefaultPosition, wxDefaultSize, wxCP_DEFAULT_STYLE);
    wxWindow* pane  = collapsible->GetPane();
    auto* paneSizer = new wxBoxSizer(wxVERTICAL);

    painterFields.enableDisablePainterButton = new wxButton(pane, wxID_ANY, "Enable painter");
    paneSizer->Add(painterFields.enableDisablePainterButton, 0, wxEXPAND | wxALL, 5);
    painterFields.enableDisablePainterButton->Bind(wxEVT_BUTTON,
                                                   [this](wxCommandEvent& e)
                                                   {
                                                       if (painterFields.terrainPainter_)
                                                       {
                                                           DisablePainter();
                                                       }
                                                       else
                                                       {
                                                           EnablePainter();
                                                       }

                                                       e.Skip();
                                                   });

    // === Painter Type wybor ===
    auto* painterTypeBox = new wxStaticBoxSizer(wxVERTICAL, pane, "Painter Type");
    wxArrayString painterTypes;
    painterTypes.Add("Height");
    painterTypes.Add("Texture");
    painterTypes.Add("Plant");

    painterFields.painterTypeCtrl =
        new wxComboBox(pane, wxID_ANY, "Height", wxDefaultPosition, wxDefaultSize, painterTypes, wxCB_READONLY);
    painterTypeBox->Add(painterFields.painterTypeCtrl, 0, wxEXPAND | wxALL, 5);
    paneSizer->Add(painterTypeBox, 0, wxEXPAND | wxALL, 5);
    painterFields.enableDisablePainterButton->SetLabelText("Enable " + painterFields.painterTypeCtrl->GetValue() + " painter");

    // === Dynamiczna sekcja z painterami ===
    auto* dynamicBook = new wxSimplebook(pane, wxID_ANY);
    dynamicBook->AddPage(BuildHeightPainterPanel(dynamicBook), "Height");
    dynamicBook->AddPage(BuildTexturePainterPanel(dynamicBook), "Texture");
    dynamicBook->AddPage(BuildPlantPainterPanel(dynamicBook), "Plant");
    paneSizer->Add(dynamicBook, 1, wxEXPAND | wxALL, 5);

    // === Obsluga zmiany typu painter ===
    painterFields.painterTypeCtrl->Bind(wxEVT_COMBOBOX,
                                        [this, dynamicBook](wxCommandEvent& evt)
                                        {
                                            wxString sel = evt.GetString();
                                            if (sel == "Height")
                                                dynamicBook->SetSelection(0);
                                            else if (sel == "Texture")
                                                dynamicBook->SetSelection(1);
                                            else if (sel == "Plant")
                                                dynamicBook->SetSelection(2);
                                            painterFields.enableDisablePainterButton->SetLabelText(
                                                "Enable " + painterFields.painterTypeCtrl->GetValue() + " painter");
                                        });

    // Ustawiamy i integrujemy sizer
    pane->SetSizer(paneSizer);
    parentSizer->Add(collapsible, 0, wxEXPAND | wxALL, 5);
    collapsible->Collapse(false);

    // Aktualizacja layoutu po zmianie stanu collapsible
    collapsible->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED,
                      [this](wxCollapsiblePaneEvent&)
                      {
                          Layout();
                          FitInside();
                          if (GetParent())
                              GetParent()->Layout();
                      });
}

wxPanel* TerrainToolPanel::BuildHeightPainterPanel(wxWindow* parent)
{
    auto* panel = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    // === Interpolation Method ===
    {
        painterFields.heightPainterFields.interpolation = CreateEnumComboBox<GameEngine::InterpolationType>(
            panel, sizer, "Interpolation Method", GameEngine::InterpolationType::Smooth, [this]() { OnUpdatePainterParam(); });
    }
    // === Brush Type ===
    painterFields.heightPainterFields.brushType =
        CreateEnumComboBox<BrushTypes>(panel, sizer, "Brush Type", BrushTypes::Circle, [this]() { OnUpdatePainterParam(); });

    // === Brush Size ===
    painterFields.heightPainterFields.brushSize =
        CreateSlider<float>(panel, sizer, "Brush Size", 1.0, 20.0, 1.0, [this](int val) { OnUpdatePainterParam(); });

    // === Blend Strength ===
    painterFields.heightPainterFields.strength =
        CreateSlider<float>(panel, sizer, "Brush Strength", -10.0f, 10.0f, 1.f, [this](int val) { OnUpdatePainterParam(); });

    // === Recalculate Normals ===
    {
        auto* btn = new wxButton(panel, wxID_ANY, "Recalculate Normals");
        sizer->Add(btn, 0, wxEXPAND | wxALL, 5);

        btn->Bind(wxEVT_BUTTON,
                  [this](wxCommandEvent&)
                  {
                      if (auto heightPainter = dynamic_cast<GameEngine::HeightPainter*>(painterFields.terrainPainter_.get()))
                      {
                          heightPainter->RecalculateTerrainNormals();
                      }
                  });
    }

    panel->SetSizer(sizer);
    return panel;
}

wxPanel* TerrainToolPanel::BuildTexturePainterPanel(wxWindow* parent)
{
    auto* panel = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    // === Interpolation Method ===
    painterFields.texturePainterFields.interpolation = CreateEnumComboBox<GameEngine::InterpolationType>(
        panel, sizer, "Interpolation Method", GameEngine::InterpolationType::Linear, [this]() { OnUpdatePainterParam(); });

    // === Brush Type ===
    painterFields.texturePainterFields.brushType =
        CreateEnumComboBox<BrushTypes>(panel, sizer, "Brush Type", BrushTypes::Circle, [this]() { OnUpdatePainterParam(); });

    // === Brush Size ===
    painterFields.texturePainterFields.brushSize =
        CreateSlider<float>(panel, sizer, "Brush Size", 1.0, 20.0, 1.0, [this](int val) { OnUpdatePainterParam(); });

    // === Blend Strength ===
    painterFields.texturePainterFields.strength =
        CreateSlider<float>(panel, sizer, "Brush Strength", 1.0, 20.0, 1.0, [this](int val) { OnUpdatePainterParam(); });

    // === Selected Texture ===
    {
        auto* box    = new wxStaticBoxSizer(wxVERTICAL, panel, "Selected Texture");
        auto* texBtn = new TextureButton(panel, std::nullopt, TextureButton::MenuOption::None,
                                         [this](const GameEngine::File& file)
                                         { painterFields.texturePainterFields.selectedTextureFile = file; });

        texBtn->Bind(wxEVT_LEFT_DOWN, &TerrainToolPanel::SelectedPainterTexture, this);
        texBtn->Bind(wxEVT_RIGHT_DOWN, &TerrainToolPanel::SelectedPainterTexture, this);

        box->Add(texBtn, 0, wxALL, 5);
        sizer->Add(box, 0, wxEXPAND | wxALL, 5);
        painterFields.texturePainterFields.selectedTextureButton = texBtn;
    }

    panel->SetSizer(sizer);
    return panel;
}

wxPanel* TerrainToolPanel::BuildPlantPainterPanel(wxWindow* parent)
{
    auto* panel = new wxPanel(parent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    // === Mode ===
    painterFields.plantPainterFields.mode = CreateEnumComboBox<GameEngine::PlantPainter::PaintMode>(
        panel, sizer, "Mode", GameEngine::PlantPainter::PaintMode::Terrain, [this]() { OnUpdatePainterParam(); });

    // === Plant Texture ===
    {
        auto onChange = [this](std::optional<GameEngine::File>, const GameEngine::File& file)
        {
            painterFields.plantPainterFields.selectedTextureFile = file;
            OnUpdatePainterParam();
        };
        auto onSelect = [this](const GameEngine::File& file)
        {
            painterFields.plantPainterFields.selectedTextureFile = file;
            OnUpdatePainterParam();
        };

        auto* box    = new wxStaticBoxSizer(wxVERTICAL, panel, "Plant Texture");
        auto* texBtn = new TextureButton(panel, std::nullopt, TextureButton::MenuOption::Change, onSelect, onChange);
        box->Add(texBtn, 0, wxALL, 5);
        sizer->Add(box, 0, wxEXPAND | wxALL, 5);
    }

    // Buttons
    {
        auto btn = new wxButton(panel, wxID_ANY, "Terrain specyfic generate");
        btn->Bind(wxEVT_BUTTON,
                  [this](auto&)
                  {
                      if (not painterFields.plantPainterFields.selectedTextureFile)
                      {
                          wxMessageBox("No texture selected for plant painter", "Error", wxOK | wxICON_ERROR);
                          return;
                      }

                      GeneratePlantsBasedOnTerrainSpecyfic();
                  });
        sizer->Add(btn, 0, wxEXPAND | wxALL, 5);
    }
    {
        auto btn = new wxButton(panel, wxID_ANY, "Texture terrain specyfic generate");
        btn->Bind(wxEVT_BUTTON,
                  [this](auto&)
                  {
                      if (not painterFields.plantPainterFields.selectedTextureFile)
                      {
                          wxMessageBox("No texture selected for plant painter", "Error", wxOK | wxICON_ERROR);
                          return;
                      }
                      GeneratePlantsBasedOnTerrainTexture();
                  });
        sizer->Add(btn, 0, wxEXPAND | wxALL, 5);
    }

    // === Brush Type ===
    painterFields.plantPainterFields.brushType =
        CreateEnumComboBox<BrushTypes>(panel, sizer, "Brush Type", BrushTypes::Circle, [this]() { OnUpdatePainterParam(); });

    // === Brush Size ===
    painterFields.plantPainterFields.brushSize =
        CreateSlider<float>(panel, sizer, "Brush Size", 0.1, 20.0, 0.5, [this](int val) { OnUpdatePainterParam(); });

    // === Density ===
    painterFields.plantPainterFields.density =
        CreateSlider<float>(panel, sizer, "Density", 0.1, 20.0, 4.0, [this](int val) { OnUpdatePainterParam(); });

    // === Randomness ===
    painterFields.plantPainterFields.randomness =
        CreateSlider<float>(panel, sizer, "Poistion randomness", 1.0, 20.0, 1.0, [this](int val) { OnUpdatePainterParam(); });

    // === Size Randomness ===
    painterFields.plantPainterFields.sizeRandomness =
        CreateSlider<float>(panel, sizer, "Size randomness", 1.0, 100.0, 1.0, [this](int val) { OnUpdatePainterParam(); });

    painterFields.plantPainterFields.baseColor = CreateColorPickerWithRandomness(
        panel, sizer, "Base Color", wxColour(255, 255, 255), [this]() { OnUpdatePainterParam(); });

    panel->SetSizer(sizer);
    return panel;
}

void TerrainToolPanel::ShowPanel(bool show)
{
    Show(show);
    isVisible = show;
}

void TerrainToolPanel::OnClose(wxCommandEvent& event)
{
    ShowPanel(false);
    event.Skip();
}

void TerrainToolPanel::RefillTerrainObjectsCtrl()
{
    generatorFields.gameObjectIdCtrl->Clear();
    generatorFields.gameObjectIdCtrl->Append("Create new terrain object",
                                             new TerrainObjectClientData(GenerateTerrainTarget::newTerrain));
    generatorFields.gameObjectIdCtrl->Append("Detect all terrain objects",
                                             new TerrainObjectClientData(GenerateTerrainTarget::forAllTerrains));
    DetectedTerrainGameObjectsAndAddToChoice();
    generatorFields.gameObjectIdCtrl->SetSelection(0);
}

void TerrainToolPanel::DetectedTerrainGameObjectsAndAddToChoice()
{
    auto terrains = scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
    for (const auto& terrain : terrains)
    {
        const auto& go = terrain->getParentGameObject();
        generatorFields.gameObjectIdCtrl->Append(go.GetName() + "(Id: " + std::to_string(go.GetId()) + ")",
                                                 new TerrainObjectClientData(go.GetId()));
    }
}

void TerrainToolPanel::GenerateTerrain(bool updateNoiseSeed)
{
    auto selectedGameObjectOptions = generatorFields.gameObjectIdCtrl->GetSelection();

    if (selectedGameObjectOptions != wxNOT_FOUND)
    {
        auto* data =
            dynamic_cast<TerrainObjectClientData*>(generatorFields.gameObjectIdCtrl->GetClientObject(selectedGameObjectOptions));
        if (data)
        {
            std::visit(visitor{[&](GenerateTerrainTarget method)
                               {
                                   switch (method)
                                   {
                                       case GenerateTerrainTarget::newTerrain:
                                           CreateAndGenerateTerrain(updateNoiseSeed);
                                           break;
                                       case GenerateTerrainTarget::forAllTerrains:
                                           GenerateForAllTerrains(updateNoiseSeed);
                                           break;
                                   }
                               },
                               [&](IdType gameObjectId) { GenerateTerrainForExistObject(updateNoiseSeed, gameObjectId); }},
                       data->GetValue());
        }
    }
}

void TerrainToolPanel::GenerateForAllTerrains(bool updateNoiseSeed)
{
    auto terrains = scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
    if (terrains.empty())
    {
        wxMessageBox("No single terrain object found in scene", "Error", wxICON_WARNING | wxOK);
        return;
    }

    GenerateTerrain(updateNoiseSeed, std::nullopt);
}

void TerrainToolPanel::CreateAndGenerateTerrain(bool updateNoiseSeed)
{
    if (auto gameObject = CreateTerrainObject())
        GenerateTerrain(updateNoiseSeed, gameObject->GetId());
}

GameEngine::GameObject* TerrainToolPanel::CreateTerrainObject()
{
    auto dlg = createEntryDialogWithSelectedText(this, "Enter terrain name:", "Crete new terrain object", "MyTerrain",
                                                 wxOK | wxCANCEL | wxCENTRE);

    std::string name{"MyTerrain"};

    while (true)
    {
        if (dlg->ShowModal() == wxID_CANCEL)
            return nullptr;

        auto value = dlg->GetValue().Trim(true).Trim(false);
        if (!value.IsEmpty())
        {
            name = value.ToStdString();
            break;
        }

        wxMessageBox("Value cannot be empty!", "Error", wxICON_WARNING | wxOK, dlg.get());
    }

    auto newTerrainGo = scene.CreateGameObject(name);
    newTerrainGo->AddComponent<GameEngine::Components::TerrainRendererComponent>();
    auto ptr = newTerrainGo.get();
    scene.AddGameObject(std::move(newTerrainGo));

    return ptr;
}
void TerrainToolPanel::GenerateTerrainForExistObject(bool updateNoiseSeed, IdType gameObjectId)
{
    GenerateTerrain(updateNoiseSeed, gameObjectId);
}

void TerrainToolPanel::GenerateTerrain(bool updateNoiseSeed, const std::optional<IdType>& gameObjectId)
{
    auto dlg = std::make_shared<LoadingDialog>(this, "Terrain generator", "Generating terrain...");

    std::thread(
        [=]()
        {
            try
            {
                GameEngine::TerrainHeightGenerator::EntryParamters entryParamters{
                    .bias = generatorFields.biasCtrl ? std::stof(generatorFields.biasCtrl->GetValue().ToStdString()) : 2.f,
                    .octaves =
                        generatorFields.octavesCtrl ? std::stoi(generatorFields.octavesCtrl->GetValue().ToStdString()) : 9u,
                    .perTerrainHeightMapsize = generatorFields.widthCtrl
                                                   ? vec2ui(std::stoi(generatorFields.widthCtrl->GetValue().ToStdString()))
                                                   : vec2ui{512, 512},
                    .gameObjectId            = gameObjectId};

                LOG_DEBUG << "Generate terrain " << entryParamters;

                GameEngine::TerrainHeightGenerator generator(scene.getComponentController(), entryParamters);

                if (updateNoiseSeed)
                {
                    generator.generateNoiseSeed();
                }

                TextureCommandEntries unoRedoCommandEntries;
                if (gameObjectId)
                {
                    if (auto go = scene.GetGameObject(*gameObjectId))
                    {
                        if (auto component = go->GetComponent<GameEngine::Components::TerrainRendererComponent>())
                        {
                            if (auto heightMap = component->GetHeightMap())
                            {
                                TextureCommandEntry entry{.component = *component,
                                                          .snapshot  = heightMap->GetImage().getImageData()};
                                unoRedoCommandEntries.push_back(std::move(entry));
                            }
                        }
                    }
                }
                else
                {
                    auto components = scene.getComponentController()
                                          .GetAllActiveComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
                    for (auto& component : components)
                    {
                        if (auto heightMap = component->GetHeightMap())
                        {
                            TextureCommandEntry entry{.component = *component, .snapshot = heightMap->GetImage().getImageData()};
                            unoRedoCommandEntries.push_back(std::move(entry));
                        }
                    }
                }

                generator.generateHeightMapsImage();

                auto multiHeightPainterCommand = std::make_unique<MultipleHeightPainterCommand>(std::move(unoRedoCommandEntries));
                UndoManager::Get().Push(std::move(multiHeightPainterCommand));
            }
            catch (...)
            {
                LOG_WARN << "Run TerrainHeightGenerator error.";
                wxMessageBox("Run TerrainHeightGenerator error", "Error", wxICON_WARNING | wxOK);
            }

            this->CallAfter([dlg]() { dlg->EndModal(wxID_OK); });
        })
        .detach();

    dlg->ShowModal();
}

void TerrainToolPanel::ImportFromMesh()
{
    wxFileDialog openFileDialog(this, "Open mesh to terrain import", ProjectManager::GetInstance().GetDataDir().string(), "",
                                "Mesh file (*.obj)|*.obj|All files (*.*)|*.*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if (openFileDialog.ShowModal() == wxID_CANCEL)
        return;

    if (auto gameObject = CreateTerrainObject())
    {
        if (auto tc = gameObject->GetComponent<GameEngine::Components::TerrainRendererComponent>())
        {
            const auto& file = openFileDialog.GetPath().ToStdString();

            wxFileDialog saveFileDialog(this, "Save new height map as", ProjectManager::GetInstance().GetDataDir().string(), "",
                                        "Terrain files (*.terrain)|*.terrain|All files (*.*)|*.*", wxFD_SAVE);

            if (saveFileDialog.ShowModal() == wxID_CANCEL)
                return;

            uint32 heightmapResultuion{2048};
            try
            {
                {
                    if (generatorFields.widthCtrl)
                    {
                        heightmapResultuion = std::stoi(generatorFields.widthCtrl->GetValue().ToStdString());
                    }
                }
            }
            catch (...)
            {
                LOG_WARN << "heightmapResultuion parse error.";
                wxMessageBox("HeightmapResultuion parse error.", "Error", wxICON_WARNING | wxOK);
            }

            auto dlg = std::make_shared<LoadingDialog>(this, "Mesh converter", "Convert mesh to terrain...");

            std::thread(
                [=, outputHeightMapPath = saveFileDialog.GetPath()]()
                {
                    if (auto heightmap =
                            tc->ConvertObjectToHeightMap(file, heightmapResultuion, outputHeightMapPath.ToStdString()))
                    {
                        tc->LoadTextures({GameEngine::Components::TerrainTexture{
                            .file = *heightmap, .tiledScale = 1.f, .type = GameEngine::TerrainTextureType::heightmap}});
                    }
                    this->CallAfter([dlg]() { dlg->EndModal(wxID_OK); });
                })
                .detach();

            dlg->ShowModal();
        }
    }
}

void TerrainToolPanel::OnUpdatePainterParam()
{
    if (painterFields.terrainPainter_)
    {
        painterFields.terrainPainter_.reset();
        EnablePainter();
    }
}

void TerrainToolPanel::EnablePainter()
{
    if (painterFields.terrainPainter_)
    {
        LOG_WARN << "Painter already enabled.";
        return;
    }

    int selection = painterFields.painterTypeCtrl->GetSelection();
    try
    {
        switch (selection)
        {
            case 0:
            {
                painterFields.terrainPainter_ = CreateHeightPainter();
            }
            break;
            case 1:
            {
                painterFields.terrainPainter_ = CreateTexturePainter();
            }
            break;
            case 2:
            {
                painterFields.terrainPainter_ = CreatePlantPainter();
            }
            break;
        }
    }
    catch (const std::runtime_error& error)
    {
        LOG_ERROR << error.what();
        wxMessageBox(error.what(), "Error", wxICON_WARNING | wxOK);
    }
    catch (...)
    {
        LOG_ERROR << "Enable painter error";
        wxMessageBox("Enable painter error", "Error", wxICON_WARNING | wxOK);
    }

    if (painterFields.terrainPainter_)
    {
        painterFields.terrainPainter_->Start();
        painterFields.terrainPainter_->SetNotifyMessageFunc([](const auto& message) { wxLogMessage(message.c_str()); });
        painterFields.enableDisablePainterButton->SetLabelText("Disable " + painterFields.painterTypeCtrl->GetValue() +
                                                               " painter");
    }
}

void TerrainToolPanel::DisablePainter()
{
    painterFields.terrainPainter_.reset();
    painterFields.enableDisablePainterButton->SetLabelText("Enable " + painterFields.painterTypeCtrl->GetValue() + " painter");

    auto engineContext  = scene.getEngineContext();
    auto& debugRenderer = engineContext->GetRenderersManager().GetDebugRenderer();
    debugRenderer.RemoveState(GameEngine::DebugRenderer::RenderState::BrushVisualization);
}

std::unique_ptr<GameEngine::TexturePainter> TerrainToolPanel::CreateTexturePainter()
{
    const auto& texturePainterFields = painterFields.texturePainterFields;
    if (not texturePainterFields.selectedTextureFile)
    {
        throw std::runtime_error("No texture file selected for texture painter.");
    }

    auto interpolation = getInterpolation(texturePainterFields.interpolation);
    auto strength      = getFloatFromCtrl(texturePainterFields.strength);
    auto radius        = getRadius(texturePainterFields.brushSize);

    auto circleBrush = std::make_unique<GameEngine::CircleBrush>(GameEngine::makeInterpolation(interpolation), radius, strength);

    auto painter =
        std::make_unique<GameEngine::TexturePainter>(GetPainterDependencies(scene), scene.GetResourceManager().GetTextureLoader(),
                                                     std::move(circleBrush), *texturePainterFields.selectedTextureFile);

    painter->SetOnPointChange(
        [this, radius](const auto& terrainPoint)
        {
            auto engineContext  = scene.getEngineContext();
            auto& debugRenderer = engineContext->GetRenderersManager().GetDebugRenderer();
            auto pos            = terrainPoint ? terrainPoint->pointOnTerrain : vec3(std::numeric_limits<float>::max());
            debugRenderer.VisualizationBrush(pos, radius.value);

            auto lmouseKeyIsPressed = engineContext->GetInputManager().GetMouseKey(KeyCodes::LMOUSE);

            auto& map = painterFields.texturePainterFields.textureCommandEntriesMap;
            auto iter = map.find(terrainPoint->terrainComponent);

            if (iter == map.end() and lmouseKeyIsPressed)
            {
                if (auto texture = terrainPoint->terrainComponent->GetTexture(GameEngine::TerrainTextureType::blendMap))
                {
                    if (auto blendmap = dynamic_cast<GameEngine::GeneralTexture*>(texture))
                    {
                        LOG_DEBUG << "create TextureCommandEntry for blend map";
                        TextureCommandEntry entry{.component = *terrainPoint->terrainComponent,
                                                  .snapshot  = blendmap->GetImage().getImageData()};

                        map.insert({terrainPoint->terrainComponent, std::move(entry)});
                    }
                }
            }
            else if (iter != map.end() and not lmouseKeyIsPressed)
            {
                TextureCommandEntries entries{std::move(iter->second)};
                auto blendMapCommand = std::make_unique<MultipleBlendmapPainterCommand>(std::move(entries));
                LOG_DEBUG << "Push blend command";
                UndoManager::Get().Push(std::move(blendMapCommand));
                map.erase(terrainPoint->terrainComponent);
            }
        });

    return painter;
}

std::unique_ptr<GameEngine::HeightPainter> TerrainToolPanel::CreateHeightPainter()
{
    LOG_DEBUG << "EnablePainter";

    const auto& heightPainterFields = painterFields.heightPainterFields;

    auto interpolation = getInterpolation(heightPainterFields.interpolation);
    auto strength      = getFloatFromCtrl(heightPainterFields.strength);
    auto radius        = getRadius(heightPainterFields.brushSize);

    auto circleBrush =
        std::make_unique<GameEngine::CircleBrush>(GameEngine::makeInterpolation(interpolation), radius, strength / 1000.f);

    std::unique_ptr<GameEngine::HeightPainter> heightPainter;

    if (interpolation == GameEngine::InterpolationType::Flatten)
    {
        heightPainter = std::make_unique<GameEngine::FlattenHeightPainter>(GetPainterDependencies(scene), std::move(circleBrush));
    }
    else if (interpolation == GameEngine::InterpolationType::Slope)
    {
        heightPainter = std::make_unique<GameEngine::SlopeHeightPainter>(GetPainterDependencies(scene), std::move(circleBrush));
    }
    else if (interpolation == GameEngine::InterpolationType::Smoothing)
    {
        heightPainter =
            std::make_unique<GameEngine::SmoothingHeightPainter>(GetPainterDependencies(scene), std::move(circleBrush));
    }
    else
    {
        heightPainter = std::make_unique<GameEngine::HeightPainter>(GetPainterDependencies(scene), std::move(circleBrush));
    }

    heightPainter->SetOnPointChange(
        [this, radius](const auto& terrainPoint)
        {
            auto engineContext  = scene.getEngineContext();
            auto& debugRenderer = engineContext->GetRenderersManager().GetDebugRenderer();
            auto pos            = terrainPoint ? terrainPoint->pointOnTerrain : vec3(std::numeric_limits<float>::max());
            debugRenderer.VisualizationBrush(pos, radius.value);

            auto& snapshot          = painterFields.heightPainterFields.snapshot;
            auto lmouseKeyIsPressed = engineContext->GetInputManager().GetMouseKey(KeyCodes::LMOUSE);
            if (not snapshot and lmouseKeyIsPressed)
            {
                snapshot = terrainPoint->terrainComponent->GetHeightMap()->GetImage().getImageData();
            }
            else if (snapshot and not lmouseKeyIsPressed)
            {
                auto heightPainterCommand =
                    std::make_unique<HeightPainterCommand>(*terrainPoint->terrainComponent, std::move(snapshot.value()));
                UndoManager::Get().Push(std::move(heightPainterCommand));
                snapshot.reset();
            }
        });
    return heightPainter;
}

std::unique_ptr<GameEngine::PlantPainter> TerrainToolPanel::CreatePlantPainter()
{
    LOG_DEBUG << "Enable Plant Painter";

    auto engineContext = scene.getEngineContext();
    if (not engineContext)
        throw std::runtime_error("Scene not init. engineContext is null");

    const auto& plantPainterFields = painterFields.plantPainterFields;

    GameEngine::PlantPainter::PaintMode mode(GameEngine::PlantPainter::PaintMode::Terrain);
    if (plantPainterFields.mode)
    {
        if (auto value =
                magic_enum::enum_cast<GameEngine::PlantPainter::PaintMode>(plantPainterFields.mode->GetValue().ToStdString()))
        {
            mode = *value;
        }
    }

    auto radius      = getRadius(plantPainterFields.brushSize);
    auto circleBrush = std::make_unique<GameEngine::CircleBrush>(
        GameEngine::makeInterpolation(GameEngine::InterpolationType::Linear), radius, 1.f);

    if (mode == GameEngine::PlantPainter::PaintMode::Erase)
    {
        LOG_DEBUG << " - Erase mode.";
        return std::make_unique<GameEngine::PlantPainter>(GetPlantPainterDependencies(scene), std::move(circleBrush));
    }

    if (not plantPainterFields.selectedTextureFile)
    {
        throw std::runtime_error("No texture file selected for plant painter.");
    }

    auto density    = getFloatFromCtrl(plantPainterFields.density);
    auto randomness = getFloatFromCtrl(plantPainterFields.randomness);

    const wxColour& wxCol = plantPainterFields.baseColor->currentColor;
    Color baseColor{vec4ui8(wxCol.Red(), wxCol.Green(), wxCol.Blue(), 255)};

    vec3 colorRandomness(0.f);
    for (int i = 0; i < 3; ++i)
    {
        double val = 0.0;
        plantPainterFields.baseColor->randomnessTexts[i]->GetValue().ToDouble(&val);
        colorRandomness[i] = std::clamp(static_cast<float>(val), 0.0f, 1.0f);
    }

    double sizeVal = 0.0;
    plantPainterFields.sizeRandomness->GetValue().ToDouble(&sizeVal);
    float sizeRandomness = std::clamp(static_cast<float>(sizeVal) / 100.0f, 0.0f, 1.0f);

    LOG_DEBUG << " - density: " << density;
    LOG_DEBUG << " - randomness: " << randomness;
    LOG_DEBUG << " - sizeRandomness: " << sizeRandomness;
    LOG_DEBUG << " - baseColor: " << baseColor;
    LOG_DEBUG << " - colorRandomness: " << colorRandomness;

    auto painter = std::make_unique<GameEngine::PlantPainter>(
        GetPlantPainterDependencies(scene), *plantPainterFields.selectedTextureFile, std::move(circleBrush), mode, baseColor,
        colorRandomness, sizeRandomness, density, randomness);

    painter->SetOnPaintCallback(
        [this](GameEngine::Components::GrassRendererComponent& plantComponent)
        {
            auto& snapshotsMap = painterFields.plantPainterFields.snapshotsMap;

            auto iter = snapshotsMap.find(&plantComponent);
            if (iter == snapshotsMap.end())
            {
                if (plantComponent.GetSsbo())
                {
                    snapshotsMap.insert({&plantComponent, plantComponent.GetSsbo()->GetData()});
                }
            }
        });

    painter->SetOnPaintEndCallback(
        [this]()
        {
            auto& snapshotsMap = painterFields.plantPainterFields.snapshotsMap;
            PlantPainterCommand::Entries entries;
            for (auto& [component, snapshot] : snapshotsMap)
            {
                entries.push_back(PlantPainterCommand::Entry{.component = *component, .snapshot = std::move(snapshot)});
            }
            snapshotsMap.clear();

            auto plantPainterCommand = std::make_unique<PlantPainterCommand>(std::move(entries));
            UndoManager::Get().Push(std::move(plantPainterCommand));
        });

    return painter;
}
void TerrainToolPanel::GeneratePlantsBasedOnTerrainTexture()
{
    auto onSelect = [this](const GameEngine::File& file)
    {
        auto dlg = std::make_shared<LoadingDialog>(this, "Plant generator", "Generate plants based on texture...");

        std::thread(
            [&]()
            {
                if (auto painter = CreatePlantPainter())
                {
                    PlantPainterCommand::Entries entries;
                    auto contexts = painter->getGenerateContextForTerrainsWithTexture(file);
                    for (auto& context : contexts)
                    {
                        if (auto plantComponent =
                                painter->getPaintedPlantComponent(context.terrainComponent->GetParentGameObject()))
                        {
                            if (plantComponent->GetSsbo())
                            {
                                entries.push_back(PlantPainterCommand::Entry{.component = *plantComponent,
                                                                             .snapshot  = plantComponent->GetSsbo()->GetData()});
                            }
                        }
                    }

                    painter->Generate(file);

                    auto plantPainterCommand = std::make_unique<PlantPainterCommand>(std::move(entries));
                    UndoManager::Get().Push(std::move(plantPainterCommand));
                }
                this->CallAfter([dlg]() { dlg->EndModal(wxID_OK); });
            })
            .detach();

        dlg->ShowModal();
    };

    std::vector<TexturePickerPopup::TexureInfo> textures;

    auto terrains = scene.getComponentController().GetAllComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
    for (const auto& terrain : terrains)
    {
        for (const auto& [type, texture] : terrain->GetTextures())
        {
            const auto& fileHandle = texture->GetFile();
            if (GameEngine::isPaintAbleTexture(type) and fileHandle)
            {
                std::visit(visitor{[&](GameEngine::File& file)
                                   {
                                       if (file.exist())
                                       {
                                           textures.push_back(TexturePickerPopup::TexureInfo{.file = file});
                                       }
                                   },
                                   [](auto&) { LOG_DEBUG << "File type not supported"; }},
                           *fileHandle);
            }
        }
    }

    auto popup = new TexturePickerPopup(this, textures, onSelect, nullptr, nullptr, nullptr);

    popup->Position(wxGetMousePosition(), wxSize(0, 0));
    popup->Popup();
}
void TerrainToolPanel::GeneratePlantsBasedOnTerrainSpecyfic()
{
    if (auto painter = CreatePlantPainter())
    {
        TerrainSelectionDialog dialog(this, scene.getComponentController(), "Select terrain to plant generation");
        if (dialog.ShowModal() == wxID_OK)
        {
            auto selection = dialog.GetChoice()->GetSelection();
            auto* data     = dynamic_cast<WxClientData<int>*>(dialog.GetChoice()->GetClientObject(selection));
            if (data)
            {
                int value = data->GetValue();

                auto dlg =
                    std::make_shared<LoadingDialog>(this, "Plant generator", "Generate plants based on terrain specyfic...");

                std::thread(
                    [&, value, p = std::move(painter)]()
                    {
                        PlantPainterCommand::Entries entries;
                        if (value == -1)
                        {
                            auto terrains = scene.getComponentController()
                                                .GetAllActiveComponentsOfType<GameEngine::Components::TerrainRendererComponent>();
                            for (const auto& terrainComponent : terrains)
                            {
                                if (auto plantComponent = p->getPaintedPlantComponent(terrainComponent->GetParentGameObject()))
                                {
                                    if (plantComponent->GetSsbo())
                                    {
                                        entries.push_back(PlantPainterCommand::Entry{
                                            .component = *plantComponent, .snapshot = plantComponent->GetSsbo()->GetData()});
                                    }
                                }
                            }

                            p->Generate(std::nullopt);
                        }
                        else
                        {
                            auto goId = static_cast<IdType>(value);

                            if (auto go = scene.GetGameObject(goId))
                            {
                                if (auto plantComponent = p->getPaintedPlantComponent(*go))
                                {
                                    if (plantComponent->GetSsbo())
                                    {
                                        entries.push_back(PlantPainterCommand::Entry{
                                            .component = *plantComponent, .snapshot = plantComponent->GetSsbo()->GetData()});
                                    }
                                }
                            }

                            p->Generate(goId);
                        }

                        auto plantPainterCommand = std::make_unique<PlantPainterCommand>(std::move(entries));
                        UndoManager::Get().Push(std::move(plantPainterCommand));

                        this->CallAfter([dlg]() { dlg->EndModal(wxID_OK); });
                    })
                    .detach();

                dlg->ShowModal();
            }
        }
    }
}
