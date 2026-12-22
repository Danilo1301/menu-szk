// Parte da Window que cuida do tamanho na tela e do triangulo de redimensionar.
// Arrastar o triangulo muda largura e altura separadas; o canto superior esquerdo fica parado.
// Ao soltar, o tamanho vale para todas as janelas.

#include "window.h"

#include "../config.h"
#include "../input.h"
#include "../utils/drawUtils.h"
#include "windowLayout.h"
#include "windowManager.h"

#include <cmath>
#include <string>

// com o triangulo fora da janela, essa fracao dele passa do canto
static constexpr float HANDLE_OUT_RATIO = 28.0f / 72.0f;

void Window::CreateResizeHandle()
{
    auto handle = _container->AddChild("resizeHandle");

    handle->style.position = "absolute";
    handle->style.right = "auto";
    handle->style.bottom = "auto";
    handle->style.transformOrigin = CVector2D(-1.0f, -1.0f);
    handle->style.backgroundColor = CRGBA(255, 255, 255, 0);
    handle->style.backgroundColorClicked = CRGBA(255, 255, 255, 0);
    handle->style.backgroundImage = GetMenuAssetPath("menu/resize_triangle.png");

    handle->hitLowerRightTriangle = true;
    handle->canBlockTouchEvents = true;
    handle->onClick->Add([]() {});   // o container so recebe toque se tiver um onClick
    handle->visible = false;

    _resizeHandle = handle;
}

CVector2D Window::GetLogicalSize()
{
    return CVector2D(CSSValue::StaticParse(_container->style.width, 0), CSSValue::StaticParse(_container->style.height, 0));
}

// a linha do triangulo tem tamanho fixo na tela, por isso nao entra na escala
float Window::GetScreenHeightFor(float scaleY)
{
    return _contentHeight * scaleY + WindowLayout::FooterHeight();
}

// a janela usa transformOrigin (0,0): left/top sao o CENTRO dela. Calculado pelo style (e nao pelo ultimo frame),
// assim duas mudancas de escala no mesmo frame nao se perdem
CVector2D Window::GetScreenTopLeft()
{
    const CVector2D size = GetLogicalSize();
    const CVector2D scale = _container->style.scale;

    return CVector2D(CSSValue::StaticParse(_container->style.left, 0) - size.x * scale.x / 2.0f,
        CSSValue::StaticParse(_container->style.top, 0) - GetScreenHeightFor(scale.y) / 2.0f);
}

void Window::SetScaleKeepingTopLeft(float scaleX, float scaleY, const CVector2D& topLeft, bool keepOnScreen)
{
    const CVector2D size = GetLogicalSize();

    _container->style.scale = CVector2D(scaleX, scaleY);

    float centerX = topLeft.x + size.x * scaleX / 2.0f;
    float centerY = topLeft.y + GetScreenHeightFor(scaleY) / 2.0f;

    if (keepOnScreen && WindowLayout::KeepOnScreen())
    {
        const IResolution screen = DrawUtils::GetBaseResolution();

        centerX = std::clamp(centerX, 0.0f, static_cast<float>(screen.width));
        centerY = std::clamp(centerY, 0.0f, static_cast<float>(screen.height));
    }

    _container->SetRelativePosition(centerX, centerY);
}

void Window::ApplyScale(float scaleX, float scaleY)
{
    // durante a abertura/fechamento quem manda na escala e a animacao
    if (!_introDone || isClosing || _closing || _resizing) return;

    SetScaleKeepingTopLeft(scaleX, scaleY, GetScreenTopLeft(), true);
}

// o triangulo e filho da janela: a escala dela e cancelada aqui, para ele ter sempre o mesmo tamanho na tela
void Window::UpdateResizeHandle()
{
    if (!_resizeHandle) return;

    const bool visible = WindowLayout::ShowHandle() && _introDone && !_closing && !isClosing;

    _resizeHandle->visible = visible;

    const CVector2D scale = _container->style.scale;

    if (!visible || scale.x < 0.01f || scale.y < 0.01f) return;

    const float size = WindowLayout::HandleSize();
    const bool inside = WindowLayout::HandleInside();
    const float out = inside ? 0.0f : size * HANDLE_OUT_RATIO;

    const float x = GetLogicalSize().x - (size - out - WindowLayout::HandleOffsetX()) / scale.x;

    // dentro: comeca onde o conteudo acaba (linha propria). Fora: encostado no canto
    const float y = _contentHeight + (WindowLayout::HandleOffsetY() - (inside ? 0.0f : size - out)) / scale.y;

    _resizeHandle->style.width = std::to_string(size) + "px";
    _resizeHandle->style.height = std::to_string(size) + "px";
    _resizeHandle->style.scale = CVector2D(1.0f / scale.x, 1.0f / scale.y);
    _resizeHandle->style.left = std::to_string(x) + "px";
    _resizeHandle->style.top = std::to_string(y) + "px";
}

void Window::ProcessResize()
{
    if (_applyScaleWhenReleased)
    {
        bool touching = false;

        for (auto& touch : *Input::GetTouches())
            if (touch.second.active) touching = true;

        if (!touching)
        {
            _applyScaleWhenReleased = false;
            ApplyScale(WindowLayout::ScaleX(), WindowLayout::ScaleY());
        }
    }

    if (!_resizeHandle) return;

    const int touchId = _resizeHandle->GetCurrentTrackingTouchId();

    if (touchId == -1)
    {
        if (_resizing) EndResize();
        return;
    }

    if (!_resizeHandle->visible || !_introDone || _closing) return;

    const InputTouch* touch = Input::GetTouch(touchId);
    const CVector2D size = GetLogicalSize();

    if (!touch || size.x <= 1.0f || _contentHeight <= 1.0f) return;

    if (!_resizing)
    {
        _resizing = true;
        _resizeTopLeft = GetScreenTopLeft();

        // distancia do dedo ate o canto, para a janela nao pular ao ser agarrada
        const CVector2D current = _container->GetCurrentSize();
        _resizeGrab = CVector2D(_resizeTopLeft.x + current.x - touch->position.x, _resizeTopLeft.y + current.y - touch->position.y);
    }

    const float right = touch->position.x + _resizeGrab.x;
    const float bottom = touch->position.y + _resizeGrab.y;

    const float minScale = WindowLayout::MIN_SCALE / 100.0f;
    const float maxScale = WindowLayout::MAX_SCALE / 100.0f;

    const float scaleX = std::clamp((right - _resizeTopLeft.x) / size.x, minScale, maxScale);
    const float scaleY =
        std::clamp((bottom - _resizeTopLeft.y - WindowLayout::FooterHeight()) / _contentHeight, minScale, maxScale);

    SetScaleKeepingTopLeft(scaleX, scaleY, _resizeTopLeft, false);
}

void Window::EndResize()
{
    _resizing = false;

    const CVector2D scale = _container->style.scale;

    if (WindowLayout::scaleXPtr) *WindowLayout::scaleXPtr = scale.x * 100.0f;
    if (WindowLayout::scaleYPtr) *WindowLayout::scaleYPtr = scale.y * 100.0f;

    // o slider "Menu size (%)" mostra a media das duas
    if (WindowLayout::scalePtr) *WindowLayout::scalePtr = std::round((scale.x + scale.y) * 50.0f);

    WindowManager::ApplyScaleToAll(scale.x, scale.y, this);

    if (WindowLayout::SaveOnRelease() && WindowLayout::save) WindowLayout::save();
}
