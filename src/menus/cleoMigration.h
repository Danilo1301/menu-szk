#pragma once

#include "../localization/localization.h"
#include "../menuSZK.h"
#include "../utils/cleoFiles.h"
#include "aml-psdk/gta_base/Vector.h"
#include "src/utils/drawUtils.h"

#include <memory>

#define CLEO64_SCRIPTS_FOLDER "/storage/emulated/0/cleo/sa/"

inline IWindow* CreateCleoWindow(const std::string& subtitle)
{
    auto screenResolution = DrawUtils::GetBaseResolution();

    auto window = menuSZK->CreateWindow(
        screenResolution.width / 2.0f, screenResolution.height / 2.0f, 1100, "CLEO 64 bits", subtitle);

    window->maxItemsPerPage = 8;

    return window;
}

inline void CreateCleoMoveResultWindow(const CleoMoveResult& result)
{
    auto window = CreateCleoWindow("");

    window->AddItem(Localization::Get("cleo_move_done") + " " + std::to_string(result.moved));

    if (result.alreadyExists > 0)
    {
        window->AddItem("~y~" + Localization::Get("cleo_move_exists") + " " + std::to_string(result.alreadyExists));
    }

    if (result.failed > 0)
    {
        window->AddItem("~r~" + Localization::Get("cleo_move_failed") + " " + std::to_string(result.failed));
    }

    if (result.moved > 0) window->AddItem(Localization::Get("cleo_move_restart"));

    window->AddButton(Localization::Get("close"), [window]() { window->Close(); });
}

// does nothing if there are no cleo files in the game folder
inline void CreateCleoMigrationWindow()
{
    const std::string gameFolder = aml->GetAndroidDataRootPath();

    auto files = FindCleoFiles(gameFolder);

    if (files.empty()) return;

    logger->Info("Found %d cleo files in %s", (int)files.size(), gameFolder.c_str());

    auto window = CreateCleoWindow(Localization::Get("cleo_move_found") + " " + std::to_string(files.size()));

    // each item is a single line, the text does not wrap
    window->AddItem(Localization::Get("cleo_move_line1"));
    window->AddItem(Localization::Get("cleo_move_line2"));
    window->AddItem(Localization::Get("cleo_move_line3"));
    window->AddItem("~y~" CLEO64_SCRIPTS_FOLDER);

    // the buttons can still be tapped while the window is closing
    auto answered = std::make_shared<bool>(false);

    window->AddButton("~g~" + Localization::Get("cleo_move_yes"),
        [window, files, answered]()
        {
            if (*answered) return;
            *answered = true;

            window->Close();

            const auto result = MoveCleoFiles(files, CLEO64_SCRIPTS_FOLDER);

            logger->Info("Cleo files: moved=%d exists=%d failed=%d", result.moved, result.alreadyExists, result.failed);

            CreateCleoMoveResultWindow(result);
        });

    window->AddButton("~r~" + Localization::Get("cleo_move_no"), [window]() { window->Close(); });
}
