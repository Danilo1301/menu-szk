# MenuSZK
[English version](README_EN.md)

---

Biblioteca de menus para GTA SA Mobile, em 32 e 64 bits. Outros mods usam ela para criar menus, widgets, layouts próprios, tocar áudios e mais.

## Libs necessárias

Antes de instalar o mod, você precisa ter o [AML (AndroidModLoader)](https://github.com/RusJJ/AndroidModLoader) no seu jogo.

### BASS Mod (libBASSMod.so), versão recomendada 1.0.0.0
Recomendado. Necessário para ter som.
Github: https://github.com/AndroidModLoader/BASSMod/releases

## Como instalar

1. Certifique-se de ter instalado o apk GTA SA AML 1.4.0 (2.00 ou 2.10) (disponível no Discord do AML), além de uma data da internet ou apenas OBB
2. Baixe o .zip do mod em [Releases](https://github.com/Danilo1301/menu-szk/releases)
3. Dentro do .zip, copie a pasta `com.rockstargames.gtasa` para onde fica sua data (em `Android/data/`, por exemplo)

### Atualizando de uma versão antiga

Na pasta `mods`, apague o `libMenuSZK_64.so` se ele existir. A versão de 64 bits agora se chama `libMenuSZK_v2_64.so`.

## Como usar

- **Painel inferior**: arraste de baixo para cima. Nele ficam os botões "Language" e "Cellphone"
- **Celular**: toque em "Cellphone". Os mods que usam o MenuSZK colocam os atalhos deles ali
- **Idioma**: toque em "Language" e escolha. A escolha vale para todos os mods que usam o MenuSZK
- **Fontes**: no celular, abra "Menu Debug Options" e toque em "Fontes" para trocar a fonte dos textos. Para adicionar uma, coloque o `.ttf` ou `.otf` em `mods/data/menuSZK/fonts`

Na versão 64 bits, se houver arquivos CLEO na pasta raiz do jogo, o MenuSZK se oferece para movê-los para `/storage/emulated/0/cleo/sa/`.

## Configurações

O arquivo `mods/data/menuSZK/settings.ini` é criado quando o jogo abre:

| Opção | O que faz |
| --- | --- |
| `language` | Idioma escolhido |
| `top_screen_credits_message` | Texto dos créditos no topo da tela |
| `top_screen_credits_message_enabled` | Mostra ou esconde esses créditos |
| `use_simple_input_system` | Sistema de toque antigo. Ative se o toque não funcionar direito |

## Arquivos do mod

Tudo fica em `mods/data/menuSZK`:

- `assets/`: imagens dos menus
- `audio/`: sons dos menus
- `fonts/`: fontes
- `layouts/`: posição e tamanho dos elementos

## Idiomas

Os textos ficam em `mods/data/localization/menuSZK/` (`english.ini`, `portuguese-br.ini`, `spanish.ini`).

## Para desenvolvedores

A interface está em [menuSZK/imenuSZK.h](menuSZK/imenuSZK.h). Pegue ela pelo AML:

```cpp
IMenuSZK* menuSZK = (IMenuSZK*)GetInterface("menuSZK_v2");

menuSZK->AddCellphoneScript("Meu mod", iconPath, []() {
    IWindow* window = menuSZK->CreateWindow(500, 500, 800, "Meu mod", "Opções");
    window->AddButton("Fechar", [window]() { window->Close(); });
});
```

Com ela dá para criar janelas com checkbox, opções, sliders e seletor de cor, criar widgets, desenhar texto e imagens, tocar áudio (inclusive 3D), criar ícones no radar, abrir o teclado e ouvir eventos de peds e veículos.

## Links

- [Discord](https://discord.gg/n3PGWaGueu)

## Créditos

- Feito com [AML](https://github.com/RusJJ/AndroidModLoader)
- Feito por DaniloSZK, editado por @CapTwilight007