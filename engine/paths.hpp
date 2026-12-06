// paths.hpp
// Makes "resources/..." paths work however the game is started.
// Problem found when testing on Linux: Resources and the level loader use
// paths relative to the *working directory*. Windows sets that to the .exe's
// folder when you double-click it (and the installer's shortcut does too),
// but a Linux terminal, desktop shortcut or file manager can start the game
// from anywhere, so "resources/fonts/..." is not found and the game exits.
#pragma once

namespace Paths {

// Moves the working directory to the folder that holds the executable, if a
// "resources" folder is there. Call it first thing in main().
// Returns true if the working directory was changed.
bool use_executable_directory();

} // namespace Paths