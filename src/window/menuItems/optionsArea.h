#pragma once

#include <algorithm>

// Largura da area do seletor de valores (o retangulo com as setas < valor >), escolhida no Menu Debug Options.
namespace OptionsArea
{
// em % da largura que cada seletor pediu
inline constexpr float MIN_PERCENT = 40.0f;
inline constexpr float MAX_PERCENT = 100.0f;

// nunca menor que as 2 setas (90 px cada) + 60 px de valor
inline constexpr float MIN_WIDTH = 240.0f;

// aponta para o valor do QuickConfig (nulo = 100%)
inline float* percentPtr = nullptr;

inline float GetWidth(float fullWidth)
{
    const float percent = std::clamp(percentPtr ? *percentPtr : MAX_PERCENT, MIN_PERCENT, MAX_PERCENT);

    return std::max(fullWidth * percent / 100.0f, std::min(fullWidth, MIN_WIDTH));
}
}   // namespace OptionsArea
