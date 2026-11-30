#pragma once
#include <GameEngine/Resources/File.h>
#include <Types.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/splitter.h>
#include <wx/wx.h>

#include <memory>
#include <optional>
#include <string>

#include "Animations/AnimationClip.h"
#include "Animations/Skeleton.h"
#include "Containers/IdPool.h"

class GLCanvas;
namespace GameEngine::Components
{
class Animator;
class RendererComponent;
}  // namespace GameEngine::Components

class AnimationViewerFrame : public wxFrame
{
public:
    AnimationViewerFrame(const wxString& title, const wxPoint& pos, const wxSize& size);
    void ShowModel(const GameEngine::File&);
    void SearchAndAddClipsFromDir(const std::string&);
    bool isObjectSelcted() const;

private:
    void CreateGameObjectBasedOnModel(const GameEngine::File&);
    void CreateGameObjectBasedOnPrefab(const GameEngine::File&);
    void RefreshAnimationList();

    void Init();
    void CreateMainMenu();
    void OnTimer(wxTimerEvent&);
    void OnAnimListContextMenu(wxContextMenuEvent& event);
    void OnExportToFile(wxCommandEvent& event);
    void OnExportAll(wxCommandEvent& event);
    int OnExportAll(const std::string&);
    void CreatePrefab(wxCommandEvent& event);
    void Clear();
    std::string GetStartupDialogPathBasedOnCurrent() const;
    void ImportCurrentObject();
    void CreateRootMontion(wxCommandEvent&);
    void ShowSkeleton(wxCommandEvent&);

    const std::optional<GameEngine::Animation::Skeleton>& GetCurrentSkeleton() const;
    const GameEngine::Animation::AnimationClip* GetSelectedClip() const;

private:
    struct CurrentGameObject
    {
        std::optional<IdType> gameObjectId;
        std::optional<GameEngine::File> currentModelFile;
        GameEngine::Components::Animator& animator;
        GameEngine::Components::RendererComponent& rendererComponent;
    };

    GLCanvas* canvas;
    wxListBox* animList;
    std::optional<CurrentGameObject> currentGameObject;
    wxTimer* timer;

    bool isInit{false};
    std::optional<GameEngine::File> showModelAfterInit;
};
