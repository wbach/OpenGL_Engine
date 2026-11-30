
#include "App.h"

#include <GameEngine/Engine/Configuration.h>
#include <Logger/Log.h>
#include <Utils/Utils.h>
#include <wx/version.h>

#include "AnimationViewer/AnimationViewerFrame.h"
#include "GuiEditor/GuiEditorFrame.h"
#include "MainFrame.h"
#include "MaterialEditor/MaterialEditorFrame.h"
#include "StartupDialog/StartupDialog.h"

bool App::OnInit()
{
    auto args = Utils::parseArguments(argc, argv);

    if (Utils::GetValue(args, "animationViewer"))
    {
        CLogger::Instance().SetLogFilename("AnimationViewerLogs.txt");
        CLogger::Instance().EnableLogs();
        LOG_DEBUG << "wxWidgets version: " << wxString(wxVERSION_STRING).ToStdString();
        LOG_DEBUG << args;

        auto* frame = new AnimationViewerFrame("AnimationViewer", wxPoint(100, 100), wxSize(800, 600));
        SetTopWindow(frame);
        frame->Show(true);
        if (auto file = Utils::GetValue(args, "file"))
        {
            frame->ShowModel(*file);
        }
        return true;
    }

    if (Utils::GetValue(args, "guiEditor"))
    {
        CLogger::Instance().SetLogFilename("GuiEdiorLogs.txt");
        CLogger::Instance().EnableLogs();
        LOG_DEBUG << "wxWidgets version: " << wxString(wxVERSION_STRING).ToStdString();
        LOG_DEBUG << args;

        std::optional<GameEngine::File> file;
        if (auto f = Utils::GetValue(args, "file"))
        {
            file = *f;
        }

        auto* frame = new GuiEditorFrame(file, "GuiEditor", wxPoint(100, 100), wxSize(1920, 1080));
        SetTopWindow(frame);
        frame->Show(true);
        return true;
    }

    if (Utils::GetValue(args, "materialEditor"))
    {
        CLogger::Instance().SetLogFilename("MaterialEditorLogs.txt");
        CLogger::Instance().EnableLogs();
        LOG_DEBUG << "wxWidgets version: " << wxString(wxVERSION_STRING).ToStdString();
        LOG_DEBUG << args;
        std::optional<GameEngine::File> file;
        if (auto f = Utils::GetValue(args, "file"))
        {
            file = *f;
        }

        auto* frame = new MaterialEditorFrame(file, "Material Editor", wxPoint(150, 150), wxSize(1400, 1000));
        SetTopWindow(frame);
        frame->Show(true);

        return true;
    }

    CLogger::Instance().SetLogFilename("WxEditorLogs.txt");
    CLogger::Instance().EnableLogs();
    EngineConf.sound.isEnabledTmpNotSerialization = false;  // disable loading sound

    LOG_DEBUG << "wxWidgets version: " << wxString(wxVERSION_STRING).ToStdString();
    auto* frame = new MainFrame("GameEngine", wxPoint(100, 100), wxSize(1920, 1080));
    SetTopWindow(frame);
    frame->Show(true);  // najpierw nie pokazujemy
    frame->Show(false);

    StartupDialog startup;
    if (startup.ShowModal() != wxID_OK)
        return false;

    frame->Init();
    frame->Show(true);
    frame->Raise();
    frame->SetFocus();

    return true;
}
