#pragma once

// Leitura do texto para as fontes personalizadas (UTF-8 -> UTF-16 + cores). Sem dependencia do jogo.

#include <string>
#include <vector>

struct FontRgb
{
    unsigned char r, g, b;
};

struct FontSpan
{
    std::u16string text;
    bool hasColor = false;   // false = cor base do texto
    FontRgb color = {0, 0, 0};
};

using FontLine = std::vector<FontSpan>;

// Cores das tags nativas. Indices iguais aos do jogo (HudColour): vermelho, verde, azul, branco, amarelo, roxo, preto
struct FontPalette
{
    FontRgb r = {180, 25, 29};
    FontRgb g = {54, 104, 44};
    FontRgb b = {50, 60, 127};
    FontRgb w = {225, 225, 225};
    FontRgb y = {226, 192, 99};
    FontRgb p = {168, 110, 252};
    FontRgb l = {0, 0, 0};
};

// Le 1 caractere. Byte que nao e UTF-8 valido e lido como Latin-1 (arquivo .ini salvo em ANSI tambem mostra acento).
inline unsigned int FontNextCodepoint(const std::string& s, size_t& i)
{
    const unsigned char c = (unsigned char)s[i];
    if (c < 0x80) { i++; return c; }

    const int len = (c >= 0xF0 && c <= 0xF4) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC2) ? 2 : 1;

    if (len > 1 && c <= 0xF4 && i + len <= s.size())
    {
        unsigned int cp = c & (0xFF >> (len + 1));
        bool valid = true;

        for (int k = 1; k < len; k++)
        {
            const unsigned char n = (unsigned char)s[i + k];
            if ((n & 0xC0) != 0x80) { valid = false; break; }
            cp = (cp << 6) | (n & 0x3F);
        }

        const bool overlong = (len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000);

        if (valid && !overlong && cp <= 0x10FFFF && (cp < 0xD800 || cp > 0xDFFF))
        {
            i += len;
            return cp;
        }
    }

    i++;
    return c;
}

inline void FontAppendUtf16(std::u16string& out, unsigned int cp)
{
    if (cp < 0x10000)
    {
        out += (char16_t)cp;
        return;
    }

    cp -= 0x10000;
    out += (char16_t)(0xD800 + (cp >> 10));
    out += (char16_t)(0xDC00 + (cp & 0x3FF));
}

// "R,G,B" (0..255, acima disso vira 255)
inline bool FontParseRgb(const std::string& tag, FontRgb& out)
{
    size_t j = 0;
    int vals[3] = {0, 0, 0};

    for (int k = 0; k < 3; k++)
    {
        while (j < tag.size() && tag[j] == ' ') j++;

        int digits = 0;
        while (j < tag.size() && tag[j] >= '0' && tag[j] <= '9')
        {
            vals[k] = vals[k] * 10 + (tag[j] - '0');
            if (++digits > 3) return false;
            j++;
        }
        if (digits == 0) return false;
        if (vals[k] > 255) vals[k] = 255;

        while (j < tag.size() && tag[j] == ' ') j++;

        if (k < 2)
        {
            if (j >= tag.size() || tag[j] != ',') return false;
            j++;
        }
    }

    if (j != tag.size()) return false;

    out = {(unsigned char)vals[0], (unsigned char)vals[1], (unsigned char)vals[2]};
    return true;
}

// Quebra o texto em linhas (~n~) e trechos de uma cor so.
// Devolve false se houver um codigo que so a fonte do jogo sabe desenhar (ex.: icones de botao ~k~):
// nesse caso o texto inteiro deve ir pelo caminho original.
inline bool FontParseText(const std::string& text, const FontPalette& pal, std::vector<FontLine>& lines)
{
    lines.assign(1, FontLine());

    FontSpan cur;

    auto flush = [&]()
    {
        if (!cur.text.empty()) lines.back().push_back(cur);
        cur.text.clear();
    };

    auto setColor = [&](bool has, FontRgb c)
    {
        flush();
        cur.hasColor = has;
        cur.color = c;
    };

    auto newLine = [&]()
    {
        flush();
        lines.emplace_back();
    };

    size_t i = 0;
    while (i < text.size())
    {
        if (text[i] == '~')
        {
            const size_t close = text.find('~', i + 1);

            if (close != std::string::npos)
            {
                const std::string tag = text.substr(i + 1, close - i - 1);
                FontRgb rgb;

                if (FontParseRgb(tag, rgb)) { setColor(true, rgb); }
                else if (tag.size() == 1)
                {
                    switch (tag[0] | 0x20)
                    {
                        case 'r': setColor(true, pal.r); break;
                        case 'g': setColor(true, pal.g); break;
                        case 'b': setColor(true, pal.b); break;
                        case 'w': setColor(true, pal.w); break;
                        case 'y': setColor(true, pal.y); break;
                        case 'p': setColor(true, pal.p); break;
                        case 'l': setColor(true, pal.l); break;
                        case 's': setColor(false, {0, 0, 0}); break;
                        case 'n': newLine(); break;
                        case 'h':
                        {
                            // clareia a cor atual (sem cor definida, nao muda)
                            if (!cur.hasColor) break;
                            auto up = [](unsigned char v) { const int x = v + v / 2; return (unsigned char)(x > 255 ? 255 : x); };
                            setColor(true, {up(cur.color.r), up(cur.color.g), up(cur.color.b)});
                            break;
                        }
                        default: return false;
                    }
                }
                else { return false; }

                i = close + 1;
                continue;
            }
        }

        const unsigned int cp = FontNextCodepoint(text, i);

        if (cp == '\n') newLine();
        else if (cp != '\r' && cp != 0) FontAppendUtf16(cur.text, cp == '\t' ? ' ' : cp);
    }

    flush();
    return true;
}
