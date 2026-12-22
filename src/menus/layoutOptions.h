#pragma once

// Opcoes de aparencia do Menu Options: titulo, seletor de valores, janelas e celular.
// Register* liga cada valor ao debugOptions.ini; Add* cria os controles na janela.

#include <algorithm>

#include "../cellphone/cellphone.h"
#include "../cellphone/cellphoneLayout.h"
#include "../localization/localization.h"
#include "../utils/quickConfig.h"
#include "../window/menuItems/optionsArea.h"
#include "../window/titleBar.h"
#include "../window/windowLayout.h"
#include "../window/windowManager.h"

namespace LayoutOptions
{
inline QuickConfig* config = nullptr;

inline bool* RegisterBool(const char* name, bool defaultValue)
{
    config->AddBool(name, defaultValue);
    return config->GetBool(name);
}

// valores fora dos limites (arquivo editado a mao) voltam para dentro
inline float* RegisterFloat(const char* name, float defaultValue, float min, float max)
{
    config->AddFloat(name, defaultValue);

    float* value = config->GetFloat(name);
    *value = std::clamp(*value, min, max);

    return value;
}

inline void Register(QuickConfig* quickConfig)
{
    config = quickConfig;
    WindowLayout::save = []() { config->Save(); };

    config->AddInt("title_bar_mode", TitleBar::Default);
    TitleBar::modePtr = config->GetInt("title_bar_mode");
    TitleBar::sizePtr = RegisterFloat("title_in_black_size", TitleBar::DEFAULT_SIZE, TitleBar::MIN_SIZE, TitleBar::MAX_SIZE);

    OptionsArea::percentPtr =
        RegisterFloat("options_area_size", OptionsArea::MAX_PERCENT, OptionsArea::MIN_PERCENT, OptionsArea::MAX_PERCENT);

    using namespace WindowLayout;

    scalePtr = RegisterFloat("menu_scale", MAX_SCALE, MIN_SCALE, MAX_SCALE);
    scaleXPtr = RegisterFloat("menu_scale_x", *scalePtr, MIN_SCALE, MAX_SCALE);
    scaleYPtr = RegisterFloat("menu_scale_y", *scalePtr, MIN_SCALE, MAX_SCALE);

    showHandlePtr = RegisterBool("show_resize_handle", true);
    saveOnReleasePtr = RegisterBool("save_resize_on_release", true);
    handleInsidePtr = RegisterBool("resize_handle_inside", false);
    handleSizePtr = RegisterFloat("resize_handle_size", DEFAULT_HANDLE_SIZE, MIN_HANDLE_SIZE, MAX_HANDLE_SIZE);
    handleXPtr = RegisterFloat("resize_handle_pos_x", 0.0f, -MAX_HANDLE_OFFSET, MAX_HANDLE_OFFSET);
    handleYPtr = RegisterFloat("resize_handle_pos_y", 0.0f, -MAX_HANDLE_OFFSET, MAX_HANDLE_OFFSET);
    keepOnScreenPtr = RegisterBool("keep_window_on_screen", true);

    CellphoneLayout::scalePtr =
        RegisterFloat("cellphone_scale", 100.0f, CellphoneLayout::MIN_SCALE, CellphoneLayout::MAX_SCALE);
    CellphoneLayout::xPtr = RegisterFloat("cellphone_pos_x", 0.0f, -CellphoneLayout::MAX_OFFSET, CellphoneLayout::MAX_OFFSET);
    CellphoneLayout::yPtr = RegisterFloat("cellphone_pos_y", 0.0f, -CellphoneLayout::MAX_OFFSET, CellphoneLayout::MAX_OFFSET);
}

// os sliders sao gravados quando a janela fecha; os seletores e checkboxes, na hora
inline void SaveOnChange(IMenuItem* item)
{
    item->onValueChange->Add([]() { config->Save(); });
}

inline void AddTitle(Window* window)
{
    auto mode = window->AddOptions(Localization::Get("options_title_bar"), 450.0f);

    mode->AddOption(TitleBar::Default, Localization::Get("options_title_default"));
    mode->AddOption(TitleBar::InBlackArea, Localization::Get("options_title_black"));
    mode->SetOptionIndex(TitleBar::GetMode() == TitleBar::InBlackArea ? 1 : 0);

    // registrado depois do indice inicial, para abrir a janela nao regravar o valor
    mode->onValueChange->Add(
        [mode]()
        {
            *TitleBar::modePtr = mode->GetCurrentOptionValue();
            config->Save();
        });

    window->AddSlider(Localization::Get("options_title_size"), TitleBar::sizePtr, TitleBar::MIN_SIZE, TitleBar::MAX_SIZE, 0);
}

inline void AddWindow(Window* window)
{
    using namespace WindowLayout;

    auto size = window->AddSlider(Localization::Get("options_menu_size"), scalePtr, MIN_SCALE, MAX_SCALE, 0);
    size->onValueChange->Add(
        [window]()
        {
            *scaleXPtr = *scalePtr;
            *scaleYPtr = *scalePtr;

            WindowManager::ApplyScaleToAll(ScaleX(), ScaleY(), window);
            // esta janela so muda ao soltar o dedo, senao o slider encolhe debaixo dele
            window->ApplyScaleWhenReleased();
        });

    SaveOnChange(window->AddCheckbox(Localization::Get("options_show_triangle"), showHandlePtr));
    SaveOnChange(window->AddCheckbox(Localization::Get("options_save_on_release"), saveOnReleasePtr));
    SaveOnChange(window->AddCheckbox(Localization::Get("options_triangle_inside"), handleInsidePtr));

    window->AddSlider(Localization::Get("options_triangle_size"), handleSizePtr, MIN_HANDLE_SIZE, MAX_HANDLE_SIZE, 0);
    window->AddSlider(Localization::Get("options_triangle_x"), handleXPtr, -MAX_HANDLE_OFFSET, MAX_HANDLE_OFFSET, 0);
    window->AddSlider(Localization::Get("options_triangle_y"), handleYPtr, -MAX_HANDLE_OFFSET, MAX_HANDLE_OFFSET, 0);

    SaveOnChange(window->AddCheckbox(Localization::Get("options_keep_on_screen"), keepOnScreenPtr));
}

inline void ApplyCellphone()
{
    if (Cellphone::ScriptsCellphone) Cellphone::ScriptsCellphone->ApplyUserLayout();
}

inline void AddCellphone(Window* window)
{
    using namespace CellphoneLayout;

    window->AddSlider(Localization::Get("options_cellphone_size"), scalePtr, MIN_SCALE, MAX_SCALE, 0)->onValueChange->Add(ApplyCellphone);
    window->AddSlider(Localization::Get("options_cellphone_x"), xPtr, -MAX_OFFSET, MAX_OFFSET, 0)->onValueChange->Add(ApplyCellphone);
    window->AddSlider(Localization::Get("options_cellphone_y"), yPtr, -MAX_OFFSET, MAX_OFFSET, 0)->onValueChange->Add(ApplyCellphone);
}

inline void AddReset(Window* window)
{
    window->AddButton(Localization::Get("options_reset_layout"),
        []()
        {
            *TitleBar::sizePtr = TitleBar::DEFAULT_SIZE;
            *OptionsArea::percentPtr = OptionsArea::MAX_PERCENT;

            *WindowLayout::scalePtr = WindowLayout::MAX_SCALE;
            *WindowLayout::scaleXPtr = WindowLayout::MAX_SCALE;
            *WindowLayout::scaleYPtr = WindowLayout::MAX_SCALE;
            *WindowLayout::handleSizePtr = WindowLayout::DEFAULT_HANDLE_SIZE;
            *WindowLayout::handleXPtr = 0.0f;
            *WindowLayout::handleYPtr = 0.0f;

            *CellphoneLayout::scalePtr = 100.0f;
            *CellphoneLayout::xPtr = 0.0f;
            *CellphoneLayout::yPtr = 0.0f;

            WindowManager::ApplyScaleToAll(1.0f, 1.0f, nullptr);
            ApplyCellphone();
            config->Save();
        });
}

inline void AddAll(Window* window)
{
    AddTitle(window);

    window->AddSlider(Localization::Get("options_area_size"), OptionsArea::percentPtr, OptionsArea::MIN_PERCENT, OptionsArea::MAX_PERCENT, 0);

    AddWindow(window);
    AddCellphone(window);
    AddReset(window);
}
}   // namespace LayoutOptions
