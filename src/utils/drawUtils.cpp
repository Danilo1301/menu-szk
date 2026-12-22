#include "drawUtils.h"

#include "../fonts/fontManager.h"
#include "../hooks.h"
#include "rgbText.h"

#include "aml-psdk/game_sa/engine/MobileMenu.h"
#include "aml-psdk/game_sa/engine/OS.h"
#include "aml-psdk/game_sa/engine/RsGlobal.h"
#include "aml-psdk/game_sa/engine/Sprite2d.h"
#include "aml-psdk/gta_base/RGBA.h"

#include "../textures/texture.h"
#include "aml-psdk/gta_base/Rect.h"
#include "aml-psdk/gta_base/Vector.h"
#include "menuSZK/imenuSZK.h"
#include "mod/logger.h"
#include "src/pch.h"

IResolution osResolution = { 0, 0 };
IResolution baseResolution = { 2400, 1080 };

IFontStyle DefaultFont;
IFontStyle CurrentFont = DefaultFont;

char s_buffer[0xFF];
unsigned short* gxt_text = new unsigned short[0xFF];

IResolution DrawUtils::GetBaseResolution()
{
    return baseResolution;
}

IFontStyle* DrawUtils::GetCurrentFont()
{
    return &CurrentFont;
}

void DrawUtils::TryFindResolution()
{
    int width = OS_ScreenGetWidth();
    int height = OS_ScreenGetHeight();

    if (width != osResolution.width || height != osResolution.height)
    {
        osResolution.width = width;
        osResolution.height = height;

        logger->Info("screen size changed!");
        logger->Info("width: %d", osResolution.width);
        logger->Info("height: %d", osResolution.height);
    }
}

void DrawUtils::DrawRect_original(CRect rect, CRGBA color)
{
    CSprite2d_DrawRect(rect, color);
}

void DrawUtils::DrawRect(CVector2D position, CVector2D size, CRGBA color)
{
    float mappedX = MapWidthToOS(position.x);
    float mappedY = MapHeightToOS(position.y);

    float mappedW = MapWidthToOS(size.x);
    float mappedH = MapHeightToOS(size.y);

    CRect rect(mappedX, mappedY, mappedX + mappedW, mappedY + mappedH);
    DrawRect_original(rect, color);
}

// largura que o texto teria na fonte do jogo (0 = desconhecida). Chamar com a fonte do jogo ja configurada
static float MeasureGameFont(const std::string& text)
{
    if (FontGetStringWidth == nullptr || text.find("~n~") != std::string::npos) return 0.0f;

    // a fonte do jogo le 1 byte por letra: tira as tags ~R,G,B~ e troca cada letra acentuada por "a"
    std::string plain;

    for (size_t i = 0; i < text.size(); i++)
    {
        const unsigned char c = (unsigned char)text[i];

        if (c == '~')
        {
            const size_t close = text.find('~', i + 1);

            if (close != std::string::npos)
            {
                const std::string tag = text.substr(i, close - i + 1);
                if (tag.find(',') == std::string::npos) plain += tag;
                i = close;
                continue;
            }
        }

        if (c < 0x80) plain += (char)c;
        else if (c >= 0xC0) plain += 'a';
    }

    snprintf(s_buffer, sizeof(s_buffer), "%s", plain.c_str());
    AsciiToGxtChar(s_buffer, gxt_text);

    return FontGetStringWidth(gxt_text, 1, 0);
}

static void PrintGameText(const std::string& text, float x, float y)
{
    snprintf(s_buffer, sizeof(s_buffer), "%s", text.c_str());
    AsciiToGxtChar(s_buffer, gxt_text);
    FontPrintString(x, y, gxt_text);
    RenderFontBuffer();
}

// texto com tags ~R,G,B~: o jogo nao as entende, entao cada cor e desenhada num pedaco, um depois do outro.
// Chamar com a fonte do jogo ja configurada
static void PrintRgbText(const std::vector<RgbSegment>& segments, CVector2D position, GameFontAlignment align, CRGBA baseColor)
{
    bool lineBreak = false;
    for (const auto& segment : segments) lineBreak |= segment.text.find("~n~") != std::string::npos;

    // sem como medir (ou com quebra de linha) nao da para encadear os pedacos: sai tudo na cor base
    if (FontGetStringWidth == nullptr || lineBreak)
    {
        std::string plain;
        for (const auto& segment : segments) plain += segment.text;

        PrintGameText(plain, position.x, position.y);
        return;
    }

    std::vector<float> widths;
    float totalWidth = 0.0f;

    for (const auto& segment : segments)
    {
        snprintf(s_buffer, sizeof(s_buffer), "%s", segment.text.c_str());
        AsciiToGxtChar(s_buffer, gxt_text);
        widths.push_back(FontGetStringWidth(gxt_text, 1, 0));
        totalWidth += widths.back();
    }

    float x = position.x;

    if (align == GameFontAlignment::ALIGN_CENTER) x -= totalWidth / 2.0f;
    if (align == GameFontAlignment::ALIGN_RIGHT) x -= totalWidth;

    FontSetOrientation(GameFontAlignment::ALIGN_LEFT);

    for (size_t i = 0; i < segments.size(); i++)
    {
        const RgbSegment& segment = segments[i];

        CRGBA color = baseColor;

        if (segment.hasColor)
        {
            color.r = segment.r;
            color.g = segment.g;
            color.b = segment.b;
        }

        FontSetColor(&color);
        PrintGameText(segment.text, x, position.y);

        x += widths[i];
    }
}

void DrawUtils::DrawText(const std::string& text, CVector2D position, IFontStyle& fontStyle, bool isTitle)
{
    position.x = MapWidthToOS(position.x);
    position.y = MapHeightToOS(position.y);

    const float lineHeight = fontStyle.size * 22.0f;

    position.y -= MapHeightToOS(lineHeight * fontStyle.scale.y) / 2;

    const float scaleX = fontStyle.size * ((float)osResolution.width / (float)baseResolution.width) * fontStyle.scale.x;

    const float scaleY = fontStyle.size * ((float)osResolution.height / (float)baseResolution.height) * fontStyle.scale.y;

    CRGBA color = fontStyle.color;
    color.a = static_cast<unsigned char>(color.a * fontStyle.opacity);

    FontSetOrientation(fontStyle.align);
    FontSetColor(&color);
    FontSetBackground(false, false);
    FontSetWrapx(3000.0f);
    FontSetScale(scaleX, scaleY);
    FontSetStyle(fontStyle.style);
    FontSetProportional(true);
    FontSetDropShadowPosition(fontStyle.dropShadowPosition);
    FontSetDropColor(&fontStyle.dropColor);

    std::string trimmedText = text;

    while (!trimmedText.empty() && trimmedText.back() == ' ') { trimmedText.pop_back(); }

    // fonte TTF escolhida pelo usuario. Draw devolve false em textos que so a fonte do jogo sabe desenhar
    if (FontManager::IsActive())
    {
        const bool* fit = FontManager::FitWidthPtr();
        const float gameWidth = fit && *fit ? MeasureGameFont(trimmedText) : 0.0f;
        const float middleY = position.y + MapHeightToOS(lineHeight * fontStyle.scale.y) / 2;

        if (FontManager::Draw(trimmedText, position.x, middleY, fontStyle, osResolution.width, osResolution.height, gameWidth, isTitle))
            return;
    }

    const std::vector<RgbSegment> segments = SplitRgbText(trimmedText);

    if (segments.size() > 1 || (!segments.empty() && segments[0].hasColor))
    {
        PrintRgbText(segments, position, fontStyle.align, color);
        return;
    }

    PrintGameText(trimmedText, position.x, position.y);
}

void DrawUtils::DrawText(std::string text, CVector2D position, CRGBA color)
{
    auto newFont = DefaultFont;
    newFont.color = color;

    DrawText(text, position, newFont);
}

void DrawUtils::DrawSprite_original(CSprite2d* sprite, CRect rect, CRGBA color)
{
    if (sprite->m_pTexture == nullptr) { LOGE("Called DrawSprite_original with a null texture"); }

    CSprite2d_DrawSprite(sprite, rect, color);
}

void DrawUtils::DrawSprite(CSprite2d* sprite, CVector2D position, CVector2D size, CRGBA color)
{
    if (sprite->m_pTexture == nullptr)
    {
        //LOGE("Called DrawSprite with a null texture");
        return;
    }

    float mappedX = MapWidthToOS(position.x);
    float mappedY = MapHeightToOS(position.y);

    float mappedW = MapWidthToOS(size.x);
    float mappedH = MapHeightToOS(size.y);

    // if (centered)
    // {
    //     mappedX -= mappedW * 0.5f;
    //     mappedY -= mappedH * 0.5f;
    // }

    CSprite2d_DrawSprite(sprite,
        CRect(mappedX,         // esquerda
            mappedY,           // topo
            mappedX + mappedW, // direita
            mappedY + mappedH  // fundo
            ),
        color);
}

void DrawUtils::DrawTexture(Texture* texture, CVector2D position, CVector2D size, CRGBA color)
{
    DrawSprite(&texture->sprite, position, size, color);
}

void DrawUtils::DrawTextureOnRadar(Texture* texture, CVector2D radarPosition, CVector2D size, CRGBA color)
{
    bool dontDrawOnBorder = true;

    float distance = LimitRadarPoint(radarPosition);

    CVector2D screenPos;
    TransformRadarPointToScreenSpace(screenPos, radarPosition);

    float mapZoom = gMobileMenu.m_fMapZoom;
    float flMenuMapScaling = (float)RsGlobal.maximumHeight / 448.0f;

    // logger->Info("mapzoom = %f", mapZoom);
    // logger->Info("flMenuMapScaling = %f", flMenuMapScaling);
    // logger->Info("testBlipSize = %f", testBlipSize);
    // logger->Info("gMobileMenu.m_fMapBaseX = %f", gMobileMenu.m_fMapBaseX);

    if (gMobileMenu.m_bDrawRadarOrMap)
    {
        screenPos.x *= (float)flMenuMapScaling;
        screenPos.y *= (float)flMenuMapScaling;

        float clampScale = mapZoom;

        screenPos.x = fminf(fmaxf(screenPos.x, (gMobileMenu.m_fMapBaseX - clampScale) * (float)RsGlobal.maximumWidth / 640.0f),
            (clampScale + gMobileMenu.m_fMapBaseX) * (float)RsGlobal.maximumWidth / 640.0f);

        screenPos.y = fminf(fmaxf(screenPos.y, (gMobileMenu.m_fMapBaseY - clampScale) * (float)RsGlobal.maximumHeight / 448.0f),
            (clampScale + gMobileMenu.m_fMapBaseY) * (float)RsGlobal.maximumHeight / 448.0f);
    }

    if (!m_pWidgets)
    {
        LOGE("pWidgets is null");
        return;
    }

    CWidget* widget = m_pWidgets[161];
    if (!widget)
    {
        LOGE("widget 161 is null");
        return;
    }

    if (gMobileMenu.m_bOpenMenuMap)
    {
        // blipSize *= fabsf(widget->m_RectScreen.right - widget->m_RectScreen.left);
    }

    CRect drawRect;

    drawRect.left = screenPos.x - (size.x / 2);
    drawRect.bottom = screenPos.y + (size.y / 2);
    drawRect.right = screenPos.x + (size.x / 2);
    drawRect.top = screenPos.y - (size.y / 2);

    DrawUtils::DrawSprite_original(&texture->sprite, drawRect, color);
}

float DrawUtils::MapWidthToOS(float value)
{
    float mappedW = (value / baseResolution.width) * osResolution.width;
    return mappedW;
}

float DrawUtils::MapHeightToOS(float value)
{
    float mappedH = (value / baseResolution.height) * osResolution.height;
    return mappedH;
}

float DrawUtils::MapWidthFromOS(float value)
{
    return (value / osResolution.width) * baseResolution.width;
}

float DrawUtils::MapHeightFromOS(float value)
{
    return (value / osResolution.height) * baseResolution.height;
}

CVector2D DrawUtils::ConvertWorldToScreenCoords(CVector worldPosition, bool useMenuCoords)
{
    RwV3d rwp = { worldPosition.x, worldPosition.y, worldPosition.z };
    RwV3d screenCoors;
    float w, h;

    CSprite_CalcScreenCoors(rwp, &screenCoors, &w, &h, true, true);

    if (useMenuCoords)
    {
        screenCoors.x = MapWidthFromOS(screenCoors.x);
        screenCoors.y = MapHeightFromOS(screenCoors.y);
    }

    return CVector2D(screenCoors.x, screenCoors.y);
}