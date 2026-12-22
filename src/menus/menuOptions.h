#pragma once

// Menu Options: ajustes do jogador (fontes, mensagens, janelas e celular).
// Os valores ficam no debugOptions.ini, registrados em CreateMenuDebugOptionsQuickConfig().

#include "../localization/localization.h"
#include "../window/windowManager.h"

#include "fontsMenu.h"
#include "layoutOptions.h"
#include "menuDebugOptions.h"

static void CreateMenuOptions()
{
    auto window = WindowManager::CreateWindow(500, 500, Localization::Get("options_title"), "", 800.0f);

    window->AddButton(Localization::Get("fonts_title"),
        [window]()
        {
            window->blocked = true;

            auto fontsWindow = CreateFontsMenu();
            fontsWindow->onClose->Add([window]() { window->blocked = false; });
        });

    {
        auto checkbox = window->AddCheckbox(
            Localization::Get("options_hide_info_messages"), debugOptions->GetBool(STR_hide_screen_info_messages));

        checkbox->onValueChange->Add([checkbox]() { ScreenDebug::Main->hideInfoMessages = checkbox->GetBoolValue(); });
    }

    LayoutOptions::AddAll(window);

    window->onClose->Add([]() { debugOptions->Save(); });
}
