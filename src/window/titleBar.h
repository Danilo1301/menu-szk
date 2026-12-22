#pragma once

#include <algorithm>

// Aparencia do titulo das janelas, escolhida no Menu Debug Options e salva no debugOptions.ini.
// Aqui ficam so os valores; quem aplica e Window::ApplyTitleBarMode.
namespace TitleBar
{
enum Mode
{
    Default = 0,         // aba azul com o titulo em cima
    InBlackArea = 2      // sem aba azul; o titulo vai centralizado dentro da parte preta
};

// tamanho do titulo (%), usado so no modo InBlackArea. 100% = fonte 3.0, a mesma da aba azul
inline constexpr float MIN_SIZE = 10.0f;
inline constexpr float MAX_SIZE = 200.0f;
inline constexpr float DEFAULT_SIZE = 50.0f;
inline constexpr float BASE_FONT_SIZE = 3.0f;

// apontam para os valores do QuickConfig (nulos = padrao)
inline int* modePtr = nullptr;
inline float* sizePtr = nullptr;

inline Mode GetMode()
{
    // qualquer outro valor salvo cai no padrao
    return modePtr && *modePtr == InBlackArea ? InBlackArea : Default;
}

inline float GetFontSize()
{
    const float percent = std::clamp(sizePtr ? *sizePtr : DEFAULT_SIZE, MIN_SIZE, MAX_SIZE);

    return BASE_FONT_SIZE * percent / 100.0f;
}
}   // namespace TitleBar
