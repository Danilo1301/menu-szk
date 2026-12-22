#include "menuItemOptions.h"

#include "../../config.h"
#include "menuSZK/imenuSZK.h"
#include <cstddef>
#include <functional>

#include "../../container/containerLoader.h"
#include "optionsArea.h"

MenuItemOptions::MenuItemOptions(Window* window, float optionsWidth) : MenuItem(window)
{
    containers = CreateOptionsContainers(container, optionsWidth);

    containers.left->onHold->Add(
        [this]()
        {
            if (!holdToChange) return;

            ChangeOptionBy(-1);
        });

    containers.right->onHold->Add(
        [this]()
        {
            if (!holdToChange) return;

            ChangeOptionBy(1);
        });

    containers.left->onClick->Add(
        [this]()
        {
            if (holdToChange) return;

            ChangeOptionBy(-1);
        });

    containers.right->onClick->Add(
        [this]()
        {
            if (holdToChange) return;

            ChangeOptionBy(1);
        });
}

MenuItemOptions::~MenuItemOptions()
{
}

void MenuItemOptions::AddOption_Internal(int value, std::string text)
{
    type = OptionsType::List;

    options.push_back({ value, text });

    UpdateOptionsValue();
}

void MenuItemOptions::SetOptionIndex(int index)
{
    if (type != OptionsType::List || options.empty()) return;

    if (index < 0)
        index = 0;
    else if (index >= (int)options.size())
        index = (int)options.size() - 1;

    if (optionsIndex == index) return;

    optionsIndex = index;

    UpdateOptionsValue();
    InvokeOnChangedValue();
}

void MenuItemOptions::SetHoldToChange(bool hold)
{
    holdToChange = hold;
}

void MenuItemOptions::ChangeOptionBy(int amount)
{
    if (type == OptionsType::List)
    {
        if (options.empty()) return;

        SetOptionIndex(optionsIndex + amount);
        return;
    }

    if (type == OptionsType::Integer)
    {
        *integerValue += integerStep * amount;

        if (*integerValue < integerMin)
            *integerValue = integerMin;
        else if (*integerValue > integerMax)
            *integerValue = integerMax;
    }
    else if (type == OptionsType::Float)
    {
        *floatValue += floatStep * amount;

        if (*floatValue < floatMin)
            *floatValue = floatMin;
        else if (*floatValue > floatMax)
            *floatValue = floatMax;
    }
    else
    {
        return;
    }

    UpdateOptionsValue();

    InvokeOnChangedValue();
}

void MenuItemOptions::SetInteger(int* value, int min, int max, int step)
{
    type = OptionsType::Integer;

    integerValue = value;
    integerMin = min;
    integerMax = max;
    integerStep = step;

    UpdateOptionsValue();
}

void MenuItemOptions::SetFloat(float* value, float min, float max, float step)
{
    type = OptionsType::Float;

    floatValue = value;
    floatMin = min;
    floatMax = max;
    floatStep = step;

    SetHoldToChange(true);

    UpdateOptionsValue();
}

void MenuItemOptions::UpdateVisuals(bool leftState, bool rightState)
{
    auto leftPng = leftState ? GetMenuAssetPath("menu/options_button_left.png") : GetMenuAssetPath("menu/options_button_left_off.png");
    auto rightPng = rightState ? GetMenuAssetPath("menu/options_button_right.png") : GetMenuAssetPath("menu/options_button_right_off.png");

    containers.left->style.backgroundImage = leftPng;
    containers.right->style.backgroundImage = rightPng;
}

void MenuItemOptions::UpdateOptionsValue()
{
    bool leftState = false;
    bool rightState = false;

    if (type == OptionsType::List)
    {
        if (options.empty()) { containers.value->text = ""; }
        else
        {
            containers.value->text = options[optionsIndex].second;

            leftState = optionsIndex > 0;
            rightState = optionsIndex + 1 < (int)options.size();
        }
    }
    else if (type == OptionsType::Integer)
    {
        containers.value->text = std::to_string(*integerValue);

        leftState = *integerValue > integerMin;
        rightState = *integerValue < integerMax;
    }
    else if (type == OptionsType::Float)
    {
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%.1f", *floatValue);

        containers.value->text = buffer;

        leftState = *floatValue > floatMin;
        rightState = *floatValue < floatMax;
    }
    else
    {
        containers.value->text = "";
    }

    UpdateVisuals(leftState, rightState);
}

void MenuItemOptions::InvokeOnChangedValue()
{
    onValueChange->Emit();
}

OptionsContainers MenuItemOptions::CreateOptionsContainers(Container* root, float optionsWidth)
{
    OptionsContainers containers;

    auto options = root->AddChild("options");
    LoadContainerFromFile(options, GetMenuLayoutPath("options.json"));

    containers.left = options->FindChild("buttonLeft");
    containers.value = options->FindChild("value");
    containers.right = options->FindChild("buttonRight");

    // largura total do controle (setas + campo). O campo do valor estica entre as duas setas.
    // Como ele e alinhado pela direita, diminuir a largura traz a seta esquerda para a direita
    auto applyWidth = [options, optionsWidth]()
    {
        options->style.width = std::to_string((int)OptionsArea::GetWidth(optionsWidth)) + "px";
    };

    applyWidth();
    options->onPreUpdateTransform->Add(applyWidth);

    return containers;
}