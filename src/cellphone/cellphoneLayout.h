#pragma once

#include <algorithm>

#include "aml-psdk/gta_base/Vector.h"

// Tamanho e posicao do celular (Menu Debug Options > debugOptions.ini). Ponteiros nulos = 100% no centro.
namespace CellphoneLayout
{
inline constexpr float MIN_SCALE = 10.0f;
inline constexpr float MAX_SCALE = 200.0f;
inline constexpr float MAX_OFFSET = 50.0f;   // deslocamento a partir do centro, em % da tela

inline float* scalePtr = nullptr;
inline float* xPtr = nullptr;
inline float* yPtr = nullptr;

// fator de escala (1.0 = padrao)
inline float Scale() { return std::clamp(scalePtr ? *scalePtr : 100.0f, MIN_SCALE, MAX_SCALE) / 100.0f; }

// centro do celular numa tela desse tamanho
inline CVector2D Center(float screenWidth, float screenHeight)
{
    const float x = std::clamp(xPtr ? *xPtr : 0.0f, -MAX_OFFSET, MAX_OFFSET);
    const float y = std::clamp(yPtr ? *yPtr : 0.0f, -MAX_OFFSET, MAX_OFFSET);

    return CVector2D(screenWidth * (0.5f + x / 100.0f), screenHeight * (0.5f + y / 100.0f));
}
}   // namespace CellphoneLayout
