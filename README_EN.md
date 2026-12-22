# MenuSZK

[Versão em português](README.md)

---

Menu library for GTA SA Mobile, 32 and 64 bits. Other mods use it to create menus, widgets and custom layouts, play audio and more.

## Required libs

Before installing the mod, you need [AML (AndroidModLoader)](https://github.com/RusJJ/AndroidModLoader) in your game.

### BASS Mod (libBASSMod.so), recommended version 1.0.0.0
Recommended. Needed for sound.
Github: https://github.com/AndroidModLoader/BASSMod/releases

## How to install

1. Make sure you have the GTA SA AML 1.4.0 apk installed (2.00 or 2.10) (available on the AML Discord), plus game data downloaded from the internet, or just the OBB
2. Download the mod .zip from [Releases](https://github.com/Danilo1301/menu-szk/releases)
3. Inside the .zip, copy the `com.rockstargames.gtasa` folder to where your data is (`Android/data/`, for example)

### Updating from an old version

In the `mods` folder, delete `libMenuSZK_64.so` if it is there. The 64-bit version is now called `libMenuSZK_v2_64.so`.

## How to use

- **Bottom panel**: swipe from bottom to top. It has the "Language" and "Cellphone" buttons
- **Cellphone**: tap "Cellphone". Mods that use MenuSZK put their shortcuts there
- **Language**: tap "Language" and pick one. It applies to every mod that uses MenuSZK
- **Fonts**: in the cellphone, open "Menu Debug Options" and tap "Fonts" to change the text font. To add one, put the `.ttf` or `.otf` in `mods/data/menuSZK/fonts`

On the 64-bit version, if there are CLEO files in the game root folder, MenuSZK offers to move them to `/storage/emulated/0/cleo/sa/`.

## Settings

The file `mods/data/menuSZK/settings.ini` is created when the game starts:

| Option | What it does |
| --- | --- |
| `language` | Selected language |
| `top_screen_credits_message` | Text of the credits at the top of the screen |
| `top_screen_credits_message_enabled` | Shows or hides those credits |
| `use_simple_input_system` | Old touch system. Turn it on if touch does not work well |

## Mod files

Everything is in `mods/data/menuSZK`:

- `assets/`: menu images
- `audio/`: menu sounds
- `fonts/`: fonts
- `layouts/`: position and size of the elements

## Languages

Texts are in `mods/data/localization/menuSZK/` (`english.ini`, `portuguese-br.ini`, `spanish.ini`).

## For developers

The interface is in [menuSZK/imenuSZK.h](menuSZK/imenuSZK.h). Get it through AML:

```cpp
IMenuSZK* menuSZK = (IMenuSZK*)GetInterface("menuSZK_v2");

menuSZK->AddCellphoneScript("My mod", iconPath, []() {
    IWindow* window = menuSZK->CreateWindow(500, 500, 800, "My mod", "Options");
    window->AddButton("Close", [window]() { window->Close(); });
});
```

With it you can create windows with checkboxes, options, sliders and a color picker, create widgets, draw text and images, play audio (3D too), add radar icons, open the keyboard and listen to ped and vehicle events.

## Links

- [Discord](https://discord.gg/n3PGWaGueu)

## Credits

- Made with [AML](https://github.com/RusJJ/AndroidModLoader)
- Made by DaniloSZK, modified by @CapTwilight007