# Linux Roblox Tools
A Linux C++ Roblox macro providing tools mainly for obbies.

Made for usage in Linux, with X11.

## Tools
- Helicopter High Jump
- Speedglitch
- COM Offset
- Laugh Clip
- Freeze Macro

## Usage
Almost everything involving the macros can be customized via the GUI.

Click the corresponding tool tab to edit its custom values.

You can set each tool's keybinds through the keybinds tab.

Make sure to read the information given in the keybinds tab to use it properly.

Every tool except the freeze macro has customizations.

To use the freeze macro, hold middle mouse button.

Make sure to not hold right click when you turn while doing a helicopter high jump.

This can cause your cursor to get stuck. To fix it, press Escape.

## Building Instructions
**This program is only written for Linux and X11.**

Wayland isn't supported, because X11 libraries are used.

### Dependencies

Make sure the libraries inside `build.sh` are installed.

### Build

Run the following command from the project root:

```bash
chmod +x build.sh
bash build.sh
```

The file should be compiled when this is done.

## Credits

This project is inspired by:
- [Spencer Macro Utilities](https://github.com/Spencer0187/Spencer-Macro-Utilities)

This project uses the following third-party libraries:

- [Dear ImGui](https://github.com/ocornut/imgui) (MIT License)
- [GLFW](https://www.glfw.org/) (zlib/libpng License)
- [nlohmann/json](https://github.com/nlohmann/json) (MIT License)
- X11 libraries (`libX11`, `libXtst`) (MIT/X11 License)

License texts are provided in the `LICENSES/` directory.