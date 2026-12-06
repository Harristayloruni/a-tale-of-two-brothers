// game_parameters.hpp
// All game constants in one place - no hard coded values, no globals.
// Source: Lab 3 "Space Invaders 2" - "Game parameters" struct with
// static constexpr members. Values come from our GDD where it gives them.
#pragma once
struct Parameters {
  // GDD "Audience and Platform": target 1080p at 60fps. We always draw in
  // 1920x1080 and the engine letterboxes onto the real window size.
  static constexpr unsigned int game_width = 1920;
  static constexpr unsigned int game_height = 1080;
  // Rooms are 30 x 15 tiles of 64 px = 1920 x 960, under a 120 px HUD band.
  static constexpr float tile_size = 64.f;
  static constexpr float hud_height = 120.f;
  // Player (the good wizard)
  static constexpr float player_radius = 22.f;
  static constexpr float player_speed = 320.f; // pixels per second (Lab 2: speeds are per second)
  static constexpr int player_max_health = 100;
  static constexpr int base_attack = 6;        // damage with no weapon
  static constexpr int inventory_slots = 6;    // GDD media list: "Up to six slots"
  // Potions (GDD rules 8b-8d)
  static constexpr int red_potion_heal = 35;   // Heal
  static constexpr float blue_potion_multiplier = 2.f; // Power: extra damage
  // Interaction
  static constexpr float interact_range = 84.f;
  static constexpr float battle_trigger_padding = 10.f;
  static constexpr float battle_cooldown = 1.2f; // seconds of safety after a fight
  // Art: Kenney "Tiny Dungeon" (CC0) - one 12x11 sheet of 16x16 tiles. Name
  // Lab 3 sprite-sheet technique: each sprite is a cut-out of this image.
  static constexpr const char *tileset = "img/tilemap_packed.png";
  static constexpr int tileset_columns = 12;
  static constexpr int tileset_tile = 16;
  static constexpr float sprite_scale = 4.f; // 16 px art drawn at 64 px (one map tile)
  // Files (relative to resources/ - Tip "Runtime Resources")
  static constexpr const char *font = "fonts/RobotoMono-Regular.ttf";
  static constexpr const char *level_folder = "resources/levels/";
  static constexpr const char *music = "sounds/music.wav";
  static constexpr const char *sfx_hit = "sounds/hit.wav";     // GDD: "oof"
  static constexpr const char *sfx_drink = "sounds/drink.wav"; // GDD: drinking sound
static constexpr const char *sfx_select = "sounds/select.wav";
};