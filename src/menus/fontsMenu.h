#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../fonts/fontManager.h"
#include "../localization/localization.h"
#include "../screenDebug/screenDebug.h"
#include "../window/windowManager.h"

// janela de escolha da fonte TTF. A fonte em uso aparece em verde.
inline Window* CreateFontsMenu()
{
    auto window = WindowManager::CreateWindow(
        500, 500, Localization::Get("fonts_title"), Localization::Get("fonts_subtitle"), 800.0f);

    // (botao, arquivo). "" = fonte padrao do jogo
    auto buttons = std::make_shared<std::vector<std::pair<MenuItem*, std::string>>>();

    // o nome do arquivo nao pode virar codigo de cor
    auto label = [](const std::string& file)
    {
        if (file.empty()) return Localization::Get("fonts_default");

        std::string name = file;
        for (char& c : name)
            if (c == '~') c = '-';
        return name;
    };

    auto refresh = [buttons, label]()
    {
        const std::string selected = FontManager::GetSelected();

        for (auto& button : *buttons)
            button.first->SetTitle((button.second == selected ? "~g~> " : "") + label(button.second));
    };

    auto addFont = [window, buttons, label, refresh](const std::string& file)
    {
        auto button = window->AddButton_Internal(label(file),
            [file, refresh]()
            {
                if (!FontManager::Select(file))
                    ScreenDebug::Main->AddLine(
                        "~r~" + Localization::Get("fonts_invalid"), ScreenLogType::Error, 4000);

                refresh();
            });

        buttons->emplace_back(button, file);
    };

    addFont("");

    const auto fonts = FontManager::ListFonts();
    for (const auto& file : fonts) addFont(file);

    if (fonts.empty())
    {
        window->AddItem(Localization::Get("fonts_none"));
        window->AddItem("mods/data/menuSZK/fonts");
    }

    refresh();

    if (auto size = FontManager::SizePtr())
    {
        auto slider = window->AddSlider(Localization::Get("fonts_size"), size, 50, 200, 0);
        slider->onValueChange->Add([]() { FontManager::Save(); });
    }

    if (auto spacing = FontManager::LetterSpacingPtr())
    {
        auto slider = window->AddSlider(Localization::Get("fonts_spacing"), spacing, -10, 30, 0);
        slider->onValueChange->Add([]() { FontManager::Save(); });
    }

    if (auto offset = FontManager::OffsetYPtr())
    {
        auto slider = window->AddSlider(Localization::Get("fonts_offset"), offset, -15, 15, 0);
        slider->onValueChange->Add([]() { FontManager::Save(); });
    }

    if (auto fit = FontManager::FitWidthPtr())
    {
        auto checkbox = window->AddCheckbox(Localization::Get("fonts_fit"), fit);
        checkbox->onValueChange->Add([]() { FontManager::Save(); });
    }

    if (auto shadow = FontManager::ShadowPtr())
    {
        auto checkbox = window->AddCheckbox(Localization::Get("fonts_shadow"), shadow);
        checkbox->onValueChange->Add([]() { FontManager::Save(); });
    }

    return window;
}
