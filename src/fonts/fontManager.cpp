#include "fontManager.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <mutex>
#include <sys/stat.h>
#include <unordered_map>

#include "aml-psdk/game_sa/engine/Sprite2d.h"
#include "aml-psdk/renderware/RwRaster.h"
#include "aml-psdk/renderware/RwTexture.h"

#include "../config.h"
#include "../hooks.h"
#include "../pch.h"
#include "../utils/quickConfig.h"
#include "fontText.h"

namespace
{
    // fonte fixa dos titulos, em menuSZK/fonts. O resto usa a do jogo, ou a escolhida na janela "Fontes"
    constexpr const char* TITLE_FONT = "SignPainterHouseScript.ttf";

    struct FontFace
    {
        jobject typeface = nullptr;   // referencia global; nullptr = nao carregada
        float capRatio = 0.71f;
    };

    // altura das letras maiusculas em unidades do layout (1080 de altura), para size = 1
    constexpr float CAP_HEIGHT_BASE = 15.0f;
    constexpr int MIN_PIXEL_SIZE = 8;
    constexpr int MAX_PIXEL_SIZE = 128;
    constexpr int MAX_TEXTURE_SIDE = 2048;
    // limites do cache (4 bytes por pixel: 4 milhoes = 16 MB)
    constexpr size_t CACHE_MAX_PIXELS = 4 * 1000 * 1000;
    constexpr size_t CACHE_MAX_ENTRIES = 400;

    float UiClampFont(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

    struct CachedText
    {
        RwTexture* texture = nullptr;   // nullptr = trecho sem nada visivel (ex.: so espacos)
        int width = 0, height = 0;
        int left = 0, top = 0;   // canto da imagem em relacao ao inicio da linha de base
        float advance = 0.0f;
        unsigned int lastFrame = 0;
    };

    JavaVM* g_vm = nullptr;
    QuickConfig* g_config = nullptr;

    // ponteiros guardados uma vez: o desenho nao procura a opcao pelo nome a cada texto
    float* g_size = nullptr;
    float* g_offsetY = nullptr;
    float* g_spacing = nullptr;
    bool* g_fitWidth = nullptr;
    bool* g_shadow = nullptr;
    jmethodID g_setLetterSpacing = nullptr;

    // referencias globais do Java
    jclass g_typefaceClass = nullptr, g_paintClass = nullptr, g_rectClass = nullptr;
    jclass g_bitmapClass = nullptr, g_canvasClass = nullptr;
    jobject g_paint = nullptr, g_rect = nullptr, g_argbConfig = nullptr;
    jmethodID g_createFromFile, g_setTypeface, g_setTextSize, g_setColor, g_measureText, g_getTextBounds;
    jmethodID g_rectInit, g_createBitmap, g_getPixels, g_recycle, g_canvasInit, g_drawText;
    jfieldID g_rectLeft, g_rectTop, g_rectRight, g_rectBottom;
    bool g_javaReady = false;

    std::mutex g_selectMutex;   // o clique do menu pode vir de outra thread
    std::string g_selected;     // escolha do usuario
    bool g_dirty = false;       // falta carregar g_selected na thread de desenho

    FontFace g_body, g_title;
    bool g_titleTried = false;

    std::unordered_map<std::u16string, CachedText> g_cache;
    size_t g_cachePixels = 0;
    FontPalette g_palette;

    JNIEnv* GetEnv()
    {
        if (!g_vm) return nullptr;

        void* env = nullptr;
        if (g_vm->GetEnv(&env, JNI_VERSION_1_6) == JNI_OK) return (JNIEnv*)env;

        JNIEnv* attached = nullptr;
#ifdef __ANDROID__
        if (g_vm->AttachCurrentThread(&attached, nullptr) != JNI_OK) return nullptr;
#else
        if (g_vm->AttachCurrentThread((void**)&attached, nullptr) != JNI_OK) return nullptr;
#endif
        return attached;
    }

    bool HadException(JNIEnv* env)
    {
        if (!env->ExceptionCheck()) return false;
        env->ExceptionClear();
        return true;
    }

    jclass GlobalClass(JNIEnv* env, const char* name)
    {
        jclass local = env->FindClass(name);
        if (HadException(env) || !local) return nullptr;

        jclass global = (jclass)env->NewGlobalRef(local);
        env->DeleteLocalRef(local);
        return global;
    }

    bool SetupJava(JNIEnv* env)
    {
        g_typefaceClass = GlobalClass(env, "android/graphics/Typeface");
        g_paintClass = GlobalClass(env, "android/graphics/Paint");
        g_rectClass = GlobalClass(env, "android/graphics/Rect");
        g_bitmapClass = GlobalClass(env, "android/graphics/Bitmap");
        g_canvasClass = GlobalClass(env, "android/graphics/Canvas");
        jclass configClass = GlobalClass(env, "android/graphics/Bitmap$Config");

        if (!g_typefaceClass || !g_paintClass || !g_rectClass || !g_bitmapClass || !g_canvasClass || !configClass)
            return false;

#define METHOD(var, cls, name, sig)                 \
    var = env->GetMethodID(cls, name, sig);         \
    if (HadException(env) || !var) return false;
#define STATIC_METHOD(var, cls, name, sig)          \
    var = env->GetStaticMethodID(cls, name, sig);   \
    if (HadException(env) || !var) return false;

        STATIC_METHOD(g_createFromFile, g_typefaceClass, "createFromFile", "(Ljava/lang/String;)Landroid/graphics/Typeface;");
        jmethodID paintInit;
        METHOD(paintInit, g_paintClass, "<init>", "(I)V");
        METHOD(g_setTypeface, g_paintClass, "setTypeface", "(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;");
        METHOD(g_setTextSize, g_paintClass, "setTextSize", "(F)V");
        METHOD(g_setColor, g_paintClass, "setColor", "(I)V");
        METHOD(g_setLetterSpacing, g_paintClass, "setLetterSpacing", "(F)V");
        METHOD(g_measureText, g_paintClass, "measureText", "(Ljava/lang/String;)F");
        METHOD(g_getTextBounds, g_paintClass, "getTextBounds", "(Ljava/lang/String;IILandroid/graphics/Rect;)V");
        METHOD(g_rectInit, g_rectClass, "<init>", "()V");
        STATIC_METHOD(g_createBitmap, g_bitmapClass, "createBitmap",
            "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
        METHOD(g_getPixels, g_bitmapClass, "getPixels", "([IIIIIII)V");
        METHOD(g_recycle, g_bitmapClass, "recycle", "()V");
        METHOD(g_canvasInit, g_canvasClass, "<init>", "(Landroid/graphics/Bitmap;)V");
        METHOD(g_drawText, g_canvasClass, "drawText", "(Ljava/lang/String;FFLandroid/graphics/Paint;)V");

#undef METHOD
#undef STATIC_METHOD

        g_rectLeft = env->GetFieldID(g_rectClass, "left", "I");
        g_rectTop = env->GetFieldID(g_rectClass, "top", "I");
        g_rectRight = env->GetFieldID(g_rectClass, "right", "I");
        g_rectBottom = env->GetFieldID(g_rectClass, "bottom", "I");

        jfieldID argb = env->GetStaticFieldID(configClass, "ARGB_8888", "Landroid/graphics/Bitmap$Config;");
        if (HadException(env) || !argb) return false;

        jobject paint = env->NewObject(g_paintClass, paintInit, 1 /* ANTI_ALIAS_FLAG */);
        jobject rect = env->NewObject(g_rectClass, g_rectInit);
        jobject config = env->GetStaticObjectField(configClass, argb);
        if (HadException(env) || !paint || !rect || !config) return false;

        g_paint = env->NewGlobalRef(paint);
        g_rect = env->NewGlobalRef(rect);
        g_argbConfig = env->NewGlobalRef(config);
        env->CallVoidMethod(g_paint, g_setColor, (jint)0xFFFFFFFF);   // branco: a cor entra na hora de desenhar

        return !HadException(env);
    }

    // confere o cabecalho do arquivo: TrueType, OpenType (CFF) ou colecao .ttc
    bool IsFontFile(const std::string& path)
    {
        FILE* file = fopen(path.c_str(), "rb");
        if (!file) return false;

        unsigned char h[4] = {0, 0, 0, 0};
        const bool read = fread(h, 1, 4, file) == 4;
        fclose(file);

        if (!read) return false;

        return memcmp(h, "\x00\x01\x00\x00", 4) == 0 || memcmp(h, "OTTO", 4) == 0 || memcmp(h, "ttcf", 4) == 0 ||
               memcmp(h, "true", 4) == 0;
    }

    void ClearCache()
    {
        for (auto& pair : g_cache)
            if (pair.second.texture) RwTextureDestroy(pair.second.texture);

        g_cache.clear();
        g_cachePixels = 0;
    }

    // apaga os textos usados ha mais tempo (nunca os do quadro atual nem os do anterior)
    void TrimCache()
    {
        if (g_cachePixels <= CACHE_MAX_PIXELS && g_cache.size() <= CACHE_MAX_ENTRIES) return;

        std::vector<std::pair<unsigned int, std::u16string>> old;

        for (auto& pair : g_cache)
            if (g_framesDrawn > pair.second.lastFrame + 1) old.emplace_back(pair.second.lastFrame, pair.first);

        std::sort(old.begin(), old.end());

        for (auto& item : old)
        {
            // folga de 25% para nao limpar a cada quadro
            if (g_cachePixels <= CACHE_MAX_PIXELS * 3 / 4 && g_cache.size() <= CACHE_MAX_ENTRIES * 3 / 4) break;

            auto it = g_cache.find(item.second);
            if (it == g_cache.end()) continue;

            if (it->second.texture) RwTextureDestroy(it->second.texture);
            g_cachePixels -= (size_t)it->second.width * it->second.height;
            g_cache.erase(it);
        }
    }

    RwTexture* CreateTexture(int width, int height, const std::vector<jint>& argb)
    {
        RwRaster* raster = RwRasterCreate(width, height, 32, (RwInt32)rwRASTERTYPETEXTURE | (RwInt32)rwRASTERFORMAT8888);
        if (!raster) return nullptr;

        RwUInt8* pixels = (RwUInt8*)RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        if (!pixels)
        {
            RwRasterDestroy(raster);
            return nullptr;
        }

        const int stride = raster->stride >= width * 4 ? raster->stride : width * 4;

        for (int y = 0; y < height; y++)
        {
            RwUInt8* row = pixels + y * stride;

            for (int x = 0; x < width; x++)
            {
                row[x * 4 + 0] = 255;
                row[x * 4 + 1] = 255;
                row[x * 4 + 2] = 255;
                row[x * 4 + 3] = (RwUInt8)(((unsigned int)argb[y * width + x]) >> 24);
            }
        }

        RwRasterUnlock(raster);

        RwTexture* texture = RwTextureCreate(raster);
        if (!texture)
        {
            RwRasterDestroy(raster);
            return nullptr;
        }

        texture->filterAddressing = 0x3302;   // filtro linear + clamp nas bordas
        return texture;
    }

    void Rasterize(JNIEnv* env, const std::u16string& text, int pixelSize, int spacing, CachedText& out)
    {
        if (env->PushLocalFrame(16) != 0)
        {
            HadException(env);
            return;
        }

        do
        {
            jstring str = env->NewString((const jchar*)text.data(), (jsize)text.size());
            if (!str) break;

            env->CallVoidMethod(g_paint, g_setTextSize, (jfloat)pixelSize);
            env->CallVoidMethod(g_paint, g_setLetterSpacing, (jfloat)(spacing / 100.0f));
            out.advance = env->CallFloatMethod(g_paint, g_measureText, str);
            env->CallVoidMethod(g_paint, g_getTextBounds, str, 0, (jint)text.size(), g_rect);
            if (env->ExceptionCheck()) break;

            const int left = env->GetIntField(g_rect, g_rectLeft);
            const int top = env->GetIntField(g_rect, g_rectTop);
            const int right = env->GetIntField(g_rect, g_rectRight);
            const int bottom = env->GetIntField(g_rect, g_rectBottom);

            if (right <= left || bottom <= top) break;   // so espacos

            // getTextBounds pode ignorar o espacamento: usa tambem o avanco e deixa folga nas bordas
            const int pad = spacing != 0 ? (std::abs(spacing) * pixelSize) / 100 + 2 : 0;
            const int inkRight = spacing > 0 ? std::max(right, (int)std::ceil(out.advance)) : right;
            const int width = std::min(inkRight - left + 4 + pad * 2, MAX_TEXTURE_SIDE);
            const int height = std::min(bottom - top + 4, MAX_TEXTURE_SIDE);

            jobject bitmap = env->CallStaticObjectMethod(g_bitmapClass, g_createBitmap, width, height, g_argbConfig);
            if (env->ExceptionCheck() || !bitmap) break;

            jobject canvas = env->NewObject(g_canvasClass, g_canvasInit, bitmap);
            if (env->ExceptionCheck() || !canvas) break;

            env->CallVoidMethod(canvas, g_drawText, str, (jfloat)(2 + pad - left), (jfloat)(2 - top), g_paint);
            if (env->ExceptionCheck()) break;

            jintArray array = env->NewIntArray(width * height);
            if (!array) break;

            env->CallVoidMethod(bitmap, g_getPixels, array, 0, width, 0, 0, width, height);
            if (env->ExceptionCheck()) break;

            std::vector<jint> argb((size_t)width * height);
            env->GetIntArrayRegion(array, 0, width * height, argb.data());
            env->CallVoidMethod(bitmap, g_recycle);

            out.texture = CreateTexture(width, height, argb);
            if (out.texture)
            {
                out.width = width;
                out.height = height;
                out.left = left - 2 - pad;
                out.top = top - 2;
            }
        } while (false);

        HadException(env);
        env->PopLocalFrame(nullptr);
    }

    const CachedText& GetText(JNIEnv* env, const std::u16string& text, int pixelSize, int spacing, bool isTitle)
    {
        std::u16string key;
        key.reserve(text.size() + 3);
        key += (char16_t)(isTitle ? 1 : 0);   // o mesmo texto muda conforme a fonte
        key += (char16_t)pixelSize;
        key += (char16_t)(spacing + 100);
        key += text;

        auto it = g_cache.find(key);

        if (it == g_cache.end())
        {
            CachedText entry;
            Rasterize(env, text, pixelSize, spacing, entry);
            entry.lastFrame = g_framesDrawn;
            g_cachePixels += (size_t)entry.width * entry.height;

            TrimCache();
            it = g_cache.emplace(std::move(key), entry).first;
        }

        it->second.lastFrame = g_framesDrawn;
        return it->second;
    }

    void ReleaseFace(JNIEnv* env, FontFace& face)
    {
        if (face.typeface) env->DeleteGlobalRef(face.typeface);
        face = FontFace();
    }

    bool LoadTypeface(JNIEnv* env, const std::string& fileName, FontFace& face)
    {
        const std::string path = FontManager::GetFontsFolder() + fileName;

        if (!IsFontFile(path) || env->PushLocalFrame(8) != 0) return false;

        bool ok = false;

        // nome em UTF-16: NewStringUTF nao aceita todos os caracteres de um nome de arquivo
        std::u16string path16;
        for (size_t i = 0; i < path.size();) FontAppendUtf16(path16, FontNextCodepoint(path, i));

        jstring str = env->NewString((const jchar*)path16.data(), (jsize)path16.size());
        jobject typeface = str ? env->CallStaticObjectMethod(g_typefaceClass, g_createFromFile, str) : nullptr;

        if (!HadException(env) && typeface)
        {
            env->CallObjectMethod(g_paint, g_setTypeface, typeface);

            // mede o "H" para todas as fontes sairem com o mesmo tamanho na tela
            jchar h = 'H';
            jstring hStr = env->NewString(&h, 1);
            env->CallVoidMethod(g_paint, g_setTextSize, 100.0f);
            env->CallVoidMethod(g_paint, g_getTextBounds, hStr, 0, 1, g_rect);

            if (!HadException(env))
            {
                const float ratio = -env->GetIntField(g_rect, g_rectTop) / 100.0f;
                face.capRatio = (ratio > 0.3f && ratio < 1.2f) ? ratio : 0.71f;
                face.typeface = env->NewGlobalRef(typeface);
                ok = face.typeface != nullptr;
            }
        }

        HadException(env);
        env->PopLocalFrame(nullptr);
        return ok;
    }

    void ReadGameColors()
    {
        // tabela de cores do HUD do jogo (assim ~r~, ~g~... saem iguais aos originais). Sem o simbolo: cores padrao.
        void* game = dlopen("libGTASA.so", RTLD_LAZY);
        if (!game) return;

        const unsigned char* table = (const unsigned char*)dlsym(game, "HudColour");
        if (!table) return;

        auto read = [table](int index, FontRgb& out)
        {
            const unsigned char* c = table + index * 4;
            if (c[3] != 0) out = {c[0], c[1], c[2]};   // tabela ainda nao preenchida: mantem o padrao
        };

        read(0, g_palette.r);
        read(1, g_palette.g);
        read(2, g_palette.b);
        read(4, g_palette.w);
        read(11, g_palette.y);
        read(7, g_palette.p);
        read(5, g_palette.l);
    }
}

void FontManager::Init(JNIEnv* env)
{
    mkdir(GetMenuFolder().c_str(), 0775);
    mkdir(GetFontsFolder().c_str(), 0775);

    g_config = new QuickConfig(GetMenuFolder() + "font.ini");
    g_config->AddString("font", "");   // "" = fonte original do jogo
    g_config->AddFloat("size", 100.0f);
    g_config->AddFloat("offset_y", 0.0f);
    g_config->AddBool("fit_width", true);
    g_config->AddBool("shadow", true);
    g_config->AddFloat("letter_spacing", 0.0f);

    g_size = g_config->GetFloat("size");
    g_offsetY = g_config->GetFloat("offset_y");
    g_spacing = g_config->GetFloat("letter_spacing");
    g_fitWidth = g_config->GetBool("fit_width");
    g_shadow = g_config->GetBool("shadow");

    g_selected = *g_config->GetString("font");
    g_dirty = true;

    if (!env || env->GetJavaVM(&g_vm) != JNI_OK)
    {
        g_vm = nullptr;
        logger->Error("FontManager: sem JavaVM, so a fonte do jogo");
        return;
    }

    g_javaReady = SetupJava(env);
    if (!g_javaReady) logger->Error("FontManager: android.graphics indisponivel, so a fonte do jogo");
}

std::string FontManager::GetFontsFolder() { return GetMenuFolder() + "fonts/"; }

std::vector<std::string> FontManager::ListFonts()
{
    std::vector<std::string> fonts;

    DIR* dir = opendir(GetFontsFolder().c_str());
    if (!dir) return fonts;

    while (dirent* entry = readdir(dir))
    {
        const std::string name = entry->d_name;
        const size_t dot = name.rfind('.');
        if (name[0] == '.' || dot == std::string::npos) continue;

        std::string ext = name.substr(dot);
        for (char& c : ext) c = (char)tolower((unsigned char)c);

        if (ext == ".ttf" || ext == ".otf" || ext == ".ttc") fonts.push_back(name);
    }

    closedir(dir);
    std::sort(fonts.begin(), fonts.end());
    return fonts;
}

bool FontManager::Select(const std::string& fileName)
{
    if (!fileName.empty() && (!g_javaReady || !IsFontFile(GetFontsFolder() + fileName))) return false;

    {
        std::lock_guard<std::mutex> lock(g_selectMutex);
        g_selected = fileName;
        g_dirty = true;
    }

    if (g_config)
    {
        *g_config->GetString("font") = fileName;
        g_config->Save();
    }

    return true;
}

std::string FontManager::GetSelected()
{
    std::lock_guard<std::mutex> lock(g_selectMutex);
    return g_selected;
}

float* FontManager::SizePtr() { return g_size; }
float* FontManager::OffsetYPtr() { return g_offsetY; }
bool* FontManager::FitWidthPtr() { return g_fitWidth; }
bool* FontManager::ShadowPtr() { return g_shadow; }
float* FontManager::LetterSpacingPtr() { return g_spacing; }

void FontManager::Save()
{
    if (g_config) g_config->Save();
}

bool FontManager::IsActive()
{
    std::string name;

    {
        std::lock_guard<std::mutex> lock(g_selectMutex);
        if (!g_dirty) return g_body.typeface || g_title.typeface;
        g_dirty = false;
        name = g_selected;
    }

    // troca de fonte: acontece aqui, na thread de desenho (que e quem pode apagar/criar texturas)
    ClearCache();

    if (!g_javaReady) return false;

    JNIEnv* env = GetEnv();
    if (!env) return false;

    ReadGameColors();
    ReleaseFace(env, g_body);

    if (!name.empty() && !LoadTypeface(env, name, g_body))
        LOGE("Fonte invalida: %s (usando a do jogo)", name.c_str());

    if (!g_titleTried)
    {
        g_titleTried = true;

        if (!LoadTypeface(env, TITLE_FONT, g_title)) LOGE("Fonte do titulo nao carregada: %s", TITLE_FONT);
    }

    return g_body.typeface || g_title.typeface;
}

bool FontManager::Draw(const std::string& text, float x, float y, const IFontStyle& style, int screenWidth,
    int screenHeight, float gameWidth, bool isTitle)
{
    // sem a fonte dos titulos, o titulo usa a mesma do resto
    const bool useTitle = isTitle && g_title.typeface;
    const FontFace& face = useTitle ? g_title : g_body;

    if (!face.typeface || screenWidth <= 0 || screenHeight <= 0) return false;

    JNIEnv* env = GetEnv();
    if (!env) return false;

    env->CallObjectMethod(g_paint, g_setTypeface, face.typeface);
    HadException(env);

    std::vector<FontLine> lines;
    if (!FontParseText(text, g_palette, lines)) return false;

    if (style.scale.x <= 0.001f || style.scale.y <= 0.001f || style.size <= 0.0f) return true;   // invisivel

    const float sizeFactor = UiClampFont(SizePtr() ? *SizePtr() : 100.0f, 50.0f, 200.0f) / 100.0f;
    const float unitY = (float)screenHeight / 1080.0f;
    const float unitX = (float)screenWidth / 2400.0f;

    // o tamanho rasterizado NAO depende da escala de animacao: abrir/fechar janela nao recria texturas
    const float capNoScale = CAP_HEIGHT_BASE * style.size * sizeFactor * unitY;
    const int pixelSize =
        std::max(MIN_PIXEL_SIZE, std::min(MAX_PIXEL_SIZE, (int)std::lround(capNoScale / face.capRatio)));

    const float cap = capNoScale * style.scale.y;
    const float ky = cap / (pixelSize * face.capRatio);
    float kx = ky / style.scale.y * style.scale.x * (unitX / unitY);

    std::vector<std::vector<CachedText>> pieces(lines.size());
    std::vector<float> widths(lines.size(), 0.0f);
    float widest = 0.0f, widestBase = 0.0f;   // widestBase = sem o espacamento escolhido
    const int spacing = (int)std::lround(UiClampFont(g_spacing ? *g_spacing : 0.0f, -10.0f, 30.0f));

    for (size_t l = 0; l < lines.size(); l++)
    {
        for (const FontSpan& span : lines[l])
        {
            pieces[l].push_back(GetText(env, span.text, pixelSize, spacing, useTitle));
            widths[l] += pieces[l].back().advance;
        }

        size_t letters = 0;
        for (const FontSpan& span : lines[l]) letters += span.text.size();

        widest = std::max(widest, widths[l]);
        widestBase = std::max(widestBase, widths[l] - letters * pixelSize * spacing / 100.0f);
    }

    // nao passar da largura que o texto teria na fonte do jogo (comprime ate 65%)
    // (compara sem o espacamento escolhido, senao a compressao desfaria o ajuste)
    if (FitWidthPtr() && *FitWidthPtr() && gameWidth > 0.0f && widestBase * kx > gameWidth)
        kx *= std::max(0.65f, gameWidth / (widestBase * kx));

    const float lineHeight = cap * 1.7f;
    const float offsetY = (OffsetYPtr() ? *OffsetYPtr() : 0.0f) * style.size * unitY * style.scale.y;
    float baseline = y + offsetY + cap / 2.0f - lineHeight * (lines.size() - 1) / 2.0f;

    const float shadow = (ShadowPtr() && !*ShadowPtr())
                             ? 0.0f
                             : style.dropShadowPosition * style.size * unitY * style.scale.y;

    const unsigned char alpha = (unsigned char)(style.color.a * UiClampFont(style.opacity, 0.0f, 1.0f));

    CSprite2d sprite;

    auto drawPiece = [&sprite](const CachedText& piece, float left, float top, float w, float h, const CRGBA& color)
    {
        sprite.m_pTexture = piece.texture;
        CSprite2d_DrawSprite(&sprite, CRect(left, top, left + w, top + h), color);
    };

    for (size_t l = 0; l < lines.size(); l++, baseline += lineHeight)
    {
        float pen = x;
        if (style.align == GameFontAlignment::ALIGN_CENTER) pen -= widths[l] * kx / 2.0f;
        else if (style.align == GameFontAlignment::ALIGN_RIGHT) pen -= widths[l] * kx;

        // sombra da linha inteira primeiro, para nao cobrir o trecho vizinho
        for (int pass = shadow != 0.0f ? 0 : 1; pass < 2; pass++)
        {
            float px = pen;

            for (size_t i = 0; i < pieces[l].size(); i++)
            {
                const CachedText& piece = pieces[l][i];

                if (piece.texture)
                {
                    CRGBA color = style.color;
                    float left = std::round(px + piece.left * kx);
                    float top = std::round(baseline + piece.top * ky);

                    if (pass == 0)
                    {
                        color = style.dropColor;
                        left += shadow;
                        top += shadow;
                    }
                    else if (lines[l][i].hasColor)
                    {
                        color.r = lines[l][i].color.r;
                        color.g = lines[l][i].color.g;
                        color.b = lines[l][i].color.b;
                    }

                    color.a = alpha;
                    drawPiece(piece, left, top, piece.width * kx, piece.height * ky, color);
                }

                px += piece.advance * kx;
            }
        }
    }

    sprite.m_pTexture = nullptr;   // a textura pertence ao cache
    return true;
}
