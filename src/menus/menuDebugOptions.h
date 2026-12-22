#pragma once

#include "../config.h"
#include "../utils/quickConfig.h"
#include "../localization/localization.h"
#include "../window/windowManager.h"

#include "../audio/audioUtils.h"
#include "../radarBlip//radarBlip.h"
#include "colorPickerMenu.h"
#include "introductionImage.h"
#include "layoutOptions.h"

inline QuickConfig* debugOptions = nullptr;

#define STR_hide_screen_info_messages "hide_screen_info_messages"

inline bool hide_screen_info_messages()
{
    if (debugOptions == nullptr) return true;

    return *debugOptions->GetBool(STR_hide_screen_info_messages);
}

static void CreateMenuDebugOptionsQuickConfig()
{
    std::string configPath = GetMenuFolder() + "debugOptions.ini";

    debugOptions = new QuickConfig(configPath);

    debugOptions->AddBool(STR_hide_screen_info_messages, true);

    debugOptions->AddBool("draw_swipe_areas", false);
    debugOptions->AddBool("draw_container_boundings", false);

    LayoutOptions::Register(debugOptions);

    ScreenDebug::Main->hideInfoMessages = *debugOptions->GetBool(STR_hide_screen_info_messages);
}

static void CreateMenuDebugOptions()
{
    static CRGBA g_color = CRGBA(0, 255, 0);
    static float g_float = 0.75f;

    auto window = WindowManager::CreateWindow(500, 500, Localization::Get("debug_title"), "", 800.0f);

    window->AddButton(Localization::Get("debug_create_introduction"), []() { CreateIntroduction(); });

    {
        auto slider = window->AddSlider(Localization::Get("debug_blip_size"), &testBlipSize, 1, 500, 0);
        slider->onValueChange->Add(
            []()
            {
                auto blips = RadarBlip::GetAll();

                for (auto blip : blips) { blip->size = testBlipSize; }
            });
    }

    window->AddCheckbox(Localization::Get("debug_draw_swipe_areas"), debugOptions->GetBool("draw_swipe_areas"));

    window->AddCheckbox(Localization::Get("debug_draw_container_boundings"), debugOptions->GetBool("draw_container_boundings"));

    window->AddButton("~y~" + Localization::Get("debug_clear_logs"), []() { ScreenDebug::Main->Clear(); });

    {
        auto item = window->AddButton(Localization::Get("debug_test_mp3"), []() { PlayTestMp3(); });
        item->AddIcon(GetMenuAssetPath("icons/script.png"));
    }

    {
        auto button = window->AddButton(Localization::Get("debug_choose_color"),
            [window]()
            {
                window->blocked = true;

                auto colorPickerWindow = CreateColorPickerMenu(Localization::Get("debug_choose_color"), &g_color);
                colorPickerWindow->onClose->Add([window]() { window->blocked = false; });
            });

        button->AddColorPreview(&g_color);
    }

    window->AddSlider_Internal(Localization::Get("debug_slider"), &g_float, 1.0f, 100.0f, 0);

    {
        auto item = window->AddButton("~r~" + Localization::Get("debug_crash"),
            []()
            {
                volatile int* ptr = nullptr;
                *ptr = 123;
            });
        item->AddIcon(GetMenuAssetPath("icons/warning.png"));
    }

    window->onClose->Add([]() { debugOptions->Save(); });
}