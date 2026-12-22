#pragma once

// Fontes personalizadas (.ttf / .otf / .ttc) em mods/data/menuSZK/fonts.
// Quem rasteriza e o proprio Android (android.graphics, via JNI); cada trecho de texto vira uma textura em cache.
// Com a fonte "Padrao" nada aqui e usado: o texto segue o caminho original do jogo.

#include <jni.h>
#include <string>
#include <vector>

#include "menuSZK/imenuSZK.h"

class FontManager
{
public:
    // chamar uma vez no preload (thread com JNIEnv valido)
    static void Init(JNIEnv* env);

    static std::string GetFontsFolder();
    static std::vector<std::string> ListFonts();   // nomes dos arquivos, em ordem alfabetica

    // "" = fonte padrao do jogo. Devolve false se o arquivo nao for uma fonte valida. A troca vale no proximo desenho.
    static bool Select(const std::string& fileName);
    static std::string GetSelected();

    static float* SizePtr();      // tamanho (%)
    static float* OffsetYPtr();   // ajuste vertical
    static bool* FitWidthPtr();   // nao deixa ficar mais largo que na fonte do jogo
    static bool* ShadowPtr();     // sombra do texto
    static float* LetterSpacingPtr();   // espaco entre letras (% do tamanho da fonte)
    static void Save();

    // true quando ha alguma fonte TTF carregada (aplica aqui a troca pendente; chamar so na thread de desenho)
    static bool IsActive();

    // posicao ja em pixels da tela (ponto de ancora: meio vertical da linha). gameWidth = largura do texto na
    // fonte do jogo (0 = desconhecida). Devolve false = desenhe com a fonte do jogo.
    static bool Draw(const std::string& text, float x, float y, const IFontStyle& style, int screenWidth,
        int screenHeight, float gameWidth, bool isTitle = false);
};
