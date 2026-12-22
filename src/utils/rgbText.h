#pragma once

// Cor RGB no texto, no formato ~R,G,B~ (ex.: ~0,255,255~), para a fonte do jogo.
// Os codigos do jogo (~b~, ~r~, ~n~...) continuam no texto. Sem dependencia do jogo.

#include <string>
#include <vector>

struct RgbSegment
{
    std::string text;
    bool hasColor = false;   // false = cor base do texto
    unsigned char r = 0, g = 0, b = 0;
};

// le uma tag "~R,G,B~" em text[start]. Devolve o tamanho dela (0 = nao e uma tag RGB). Valores acima de 255 viram 255
inline size_t ParseRgbTag(const std::string& text, size_t start, RgbSegment& out)
{
    if (start >= text.size() || text[start] != '~') return 0;

    size_t i = start + 1;
    int values[3] = {0, 0, 0};

    auto skipSpaces = [&]()
    {
        while (i < text.size() && text[i] == ' ') i++;
    };

    for (int k = 0; k < 3; k++)
    {
        skipSpaces();

        int digits = 0;

        while (i < text.size() && text[i] >= '0' && text[i] <= '9' && digits < 3)
        {
            values[k] = values[k] * 10 + (text[i] - '0');
            digits++;
            i++;
        }

        if (digits == 0) return 0;

        skipSpaces();

        // "," entre os valores e "~" no final
        if (i >= text.size() || text[i] != (k < 2 ? ',' : '~')) return 0;

        i++;
    }

    out.hasColor = true;
    out.r = static_cast<unsigned char>(values[0] > 255 ? 255 : values[0]);
    out.g = static_cast<unsigned char>(values[1] > 255 ? 255 : values[1]);
    out.b = static_cast<unsigned char>(values[2] > 255 ? 255 : values[2]);

    return i - start;
}

// quebra o texto nas tags ~R,G,B~ (que saem do texto). Sem tag RGB o resultado tem no maximo 1 pedaco
inline std::vector<RgbSegment> SplitRgbText(const std::string& text)
{
    std::vector<RgbSegment> segments;
    RgbSegment current;

    for (size_t i = 0; i < text.size();)
    {
        RgbSegment next;
        const size_t tagSize = ParseRgbTag(text, i, next);

        if (tagSize > 0)
        {
            if (!current.text.empty()) segments.push_back(current);

            current = next;
            i += tagSize;
            continue;
        }

        // copia o codigo do jogo inteiro, para o "~" que fecha nao ser lido como o inicio de uma tag RGB
        size_t end = i + 1;

        if (text[i] == '~')
        {
            const size_t close = text.find('~', i + 1);
            end = close == std::string::npos ? text.size() : close + 1;
        }

        current.text.append(text, i, end - i);
        i = end;
    }

    if (!current.text.empty()) segments.push_back(current);

    return segments;
}
