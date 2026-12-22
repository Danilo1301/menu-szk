#pragma once

#include <algorithm>
#include <functional>

// Tamanho e posicao das janelas do menu (Menu Debug Options > debugOptions.ini).
// Aqui ficam so os valores; os ponteiros apontam para o QuickConfig (nulos = padrao).
namespace WindowLayout
{
// escala das janelas (%). 100% e o tamanho padrao e tambem o maximo: so da para diminuir
inline constexpr float MIN_SCALE = 10.0f;
inline constexpr float MAX_SCALE = 100.0f;

// triangulo de redimensionar (px da tela)
inline constexpr float MIN_HANDLE_SIZE = 20.0f;
inline constexpr float MAX_HANDLE_SIZE = 200.0f;
inline constexpr float DEFAULT_HANDLE_SIZE = 72.0f;
inline constexpr float MAX_HANDLE_OFFSET = 200.0f;

inline float* scalePtr = nullptr;    // slider "Menu size (%)": largura e altura juntas
inline float* scaleXPtr = nullptr;   // largura (slider ou triangulo)
inline float* scaleYPtr = nullptr;   // altura (slider ou triangulo)

inline bool* showHandlePtr = nullptr;
inline bool* saveOnReleasePtr = nullptr;
inline bool* handleInsidePtr = nullptr;    // triangulo dentro da janela, numa linha so dele
inline float* handleSizePtr = nullptr;
inline float* handleXPtr = nullptr;        // deslocamento a partir da posicao padrao
inline float* handleYPtr = nullptr;

inline bool* keepOnScreenPtr = nullptr;    // o centro da janela nao sai da tela

inline std::function<void()> save;         // grava o debugOptions.ini

inline float ClampScale(float percent) { return std::clamp(percent, MIN_SCALE, MAX_SCALE); }

// fatores de escala (1.0 = padrao)
inline float ScaleX() { return ClampScale(scaleXPtr ? *scaleXPtr : MAX_SCALE) / 100.0f; }
inline float ScaleY() { return ClampScale(scaleYPtr ? *scaleYPtr : MAX_SCALE) / 100.0f; }

inline bool ShowHandle() { return showHandlePtr ? *showHandlePtr : true; }
inline bool SaveOnRelease() { return saveOnReleasePtr ? *saveOnReleasePtr : true; }
inline bool HandleInside() { return handleInsidePtr ? *handleInsidePtr : false; }
inline bool KeepOnScreen() { return keepOnScreenPtr ? *keepOnScreenPtr : true; }

inline float HandleSize() { return std::clamp(handleSizePtr ? *handleSizePtr : DEFAULT_HANDLE_SIZE, MIN_HANDLE_SIZE, MAX_HANDLE_SIZE); }
inline float HandleOffsetX() { return std::clamp(handleXPtr ? *handleXPtr : 0.0f, -MAX_HANDLE_OFFSET, MAX_HANDLE_OFFSET); }
inline float HandleOffsetY() { return std::clamp(handleYPtr ? *handleYPtr : 0.0f, -MAX_HANDLE_OFFSET, MAX_HANDLE_OFFSET); }

// altura (px da tela) da linha do triangulo no rodape da janela. So existe com ele visivel e dentro
inline float FooterHeight() { return ShowHandle() && HandleInside() ? HandleSize() : 0.0f; }
}   // namespace WindowLayout
