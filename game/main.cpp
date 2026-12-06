// main.cpp - A Tale of Two Brothers (Group O)
// "main.cpp becoming a small part that glues it all together" (Lab 5).
// Order follows Lab 7: initialise physics before everything, shut it down
// after everything. ADDED: settings, input, audio start-up and shutdown.
#include "audio.hpp"
#include "engine.hpp"
#include "game_parameters.hpp"
#include "input.hpp"
#include "physics.hpp"
#include "resources.hpp"
#include "scenes.hpp"
#include "settings.hpp"
#include <exception>
#include <iostream>
#include "paths.hpp"
using param = Parameters;
int main() {
  try {
    Paths::use_executable_directory(); // linux fix
    Settings::load();      // user preferences from disk (resolution, keys, volume)
    Input::initialise();   // default + saved key/controller bindings
    Audio::initialise();
    Physics::initialise(); // Lab 7
    Scenes::menu = std::make_shared<MenuScene>();
    Scenes::settings = std::make_shared<SettingsScene>();
    Scenes::dungeon = std::make_shared<DungeonScene>();
    Scenes::battle = std::make_shared<BattleScene>();
    Scenes::end = std::make_shared<EndScene>();
    // Scenes are loaded the first time they become active (GameSystem).
    GameSystem::set_debug_font(param::font);
    GameSystem::set_active_scene(Scenes::menu);
    GameSystem::start(param::game_width, param::game_height, "A Tale of Two Brothers", true);
    // Destroy every scene's entities (and Box2D bodies) before the world.
    for (const std::shared_ptr<Scene> &s : 
std::initializer_list<std::shared_ptr<Scene>>{
             Scenes::menu, Scenes::settings, Scenes::dungeon, Scenes::battle, 
Scenes::end}) {
      if (s->is_loaded()) s->unload();
    }
    Scenes::menu.reset();
    Scenes::settings.reset();
    Scenes::dungeon.reset();
    Scenes::battle.reset();
    Scenes::end.reset();
    Input::save_to_settings();
    Settings::save();
    Audio::shutdown();
    Physics::shutdown(); // Lab 7
Resources::clear();
} catch (const std::exception &e) {
std::cerr << "Fatal error: " << e.what() << std::endl;
return 1;
}
return 0;
}