# Branding artwork

Drop artwork in this directory and `modules/ledge_branding/SCsub` picks it up on
the next build. A file that is not here leaves that piece with Godot's stock
artwork, so you can replace them one at a time.

| File | Used for | Stock equivalent |
|---|---|---|
| `splash.png` | Boot splash of the editor and of exported projects | `main/splash.png` (800x600) |
| `splash_editor.png` | Editor and project manager splash. Optional: when present, the build turns on `no_editor_splash=no` to use it. | None (upstream ships none) |
| `app_icon.png` | Window icon at run time, and the icon used inside the engine | `main/app_icon.png` (128x128) |
| `icon.ico` | Windows `.exe` icon (Explorer, taskbar, shortcuts) | `platform/windows/godot.ico` |
| `console_icon.ico` | Icon of the `.console.exe` wrapper. Optional, falls back to `icon.ico`. | `platform/windows/godot_console.ico` |

Only `icon.ico` affects Windows specifically; the PNGs are cross-platform.

For `icon.ico`, a multi-resolution ICO (16, 24, 32, 48, 64, 128, 256 px) looks
right in Explorer at every size. PNG-compressed 256 px entries are accepted.
