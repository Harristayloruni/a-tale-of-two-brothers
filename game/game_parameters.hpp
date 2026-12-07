//Game parameters file

#pragma once
struct Parameters {
  //Target 1080p at 60fps, draw in1920x1080 and the engine letterboxes onto the real size
  static constexpr unsigned int game_width = 1920;
  static constexpr unsigned int game_height = 1080;

  //Rooms are 30 x 15 tiles of 64 px = 1920 x 960, under a 120 px HUD band
  static constexpr float tile_size = 64.f;
  static constexpr float hud_height = 120.f;

  //Player (the good wizard) section 
  static constexpr float player_radius = 22.f;
  static constexpr float player_speed = 320.f; 
  static constexpr int player_max_health = 100;
  static constexpr int base_attack = 6;        
  static constexpr int inventory_slots = 6;    
  
  //Potions
  static constexpr int red_potion_heal = 35;   //Heal
  static constexpr float blue_potion_multiplier = 2.f; //Power from potion that gives extra damage

  //Interaction
  static constexpr float interact_range = 84.f;
  static constexpr float battle_trigger_padding = 10.f;
  static constexpr float battle_cooldown = 1.2f; //Seconds of safety after a fight

  //Art by Kenney "Tiny Dungeon", one 12x11 sheet of 16x16 tiles
  static constexpr const char *tileset = "img/tilemap_packed.png";
  static constexpr int tileset_columns = 12;
  static constexpr int tileset_tile = 16;
  static constexpr float sprite_scale = 4.f;

  //Files
  static constexpr const char *font = "fonts/RobotoMono-Regular.ttf";
  static constexpr const char *level_folder = "resources/levels/";
  static constexpr const char *music = "sounds/music.ogg";
  static constexpr const char *sfx_hit = "sounds/hit.wav";     // GDD: "oof"
  static constexpr const char *sfx_drink = "sounds/drink.wav"; // GDD: drinking sound
static constexpr const char *sfx_select = "sounds/select.wav";
};