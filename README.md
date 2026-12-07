# A Tale of Two Brothers

A 2D top-down dungeon crawler made in C++ and SFML for our SET09121 Games Engineering coursework (Group O).

You play as a wizard fighting through a dungeon to defeat the Evil Wizard. Explore rooms, fight enemies and collect items, but you can only carry a few at a time.

## How to play

1. Go to the [Releases page](../../releases/latest) and download your operating systems installer.
2. Run the installer and follow the steps.
3. Open the game from the Start Menu.

To uninstall, go to Settings > Apps on Windows.

## Controls

| Action | Keyboard | Controller |
|---|---|---|
| Move | WASD | Left stick |
| Interact / use item | E | X |
| Switch item | Mouse wheel | LB / RB |
| Pause | Esc | Start |

You can change the controls, resolution and window mode in the Settings menu. Your settings are saved for next time.

## Building from source

You need CMake 3.22+ and a C++17 compiler (we used MinGW). SFML 2.6.2 and Box2D v3.1.1
are included as git submodules.

```bash
git clone --recursive https://github.com/<your-username>/a-tale-of-two-brothers.git
cd a-tale-of-two-brothers
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\bin\tale_of_two_brothers.exe
```

## Credits

Made by Ashlynn Copenhaver, Erin Lennox and Harris Taylor. 
The engine is based on the SET09121 lab code from Edinburgh Napier University. 
Art and sounds by Kenney, music by Memoraphile (all CC0). 
Full credits are in [resources/CREDITS.txt](resources/CREDITS.txt).