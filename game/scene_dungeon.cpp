// scene_dungeon.cpp - exploring rooms.
// Brings the engine together:
//  - LevelSystem loads/renders the room text file      
//  - entities built from components                     
//  - wall tiles merged into static physics bodies       
//  - the wizard moved by PlayerPhysicsComponent         
//(Lab 4)
//(Lab 5)
//(Lab 6, Lab 7-2)
//(Lab 7)
//  - enemies driven by state machines + A* + steering   (Labs 8, 9)
// GDD rules implemented here: one room at a time, walls block, exits lead on,
// a level's exit stays locked until its boss is defeated, chests + 6-slot bag.
#include "ai_cmps.hpp"
#include "audio.hpp"
#include "game_cmps.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "input.hpp"
#include "level_system.hpp"
#include "math.hpp"
#include "physics_cmps.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "scenes.hpp"
#include <random>
using param = Parameters;
using ls = LevelSystem;
DungeonScene::DungeonScene() { _uses_physics = true; }
const RoomDef &DungeonScene::_room() const {
  return levels()[static_cast<size_t>
(PlayerData::level)].rooms[static_cast<size_t>(PlayerData::room)];
}
void DungeonScene::load() {
  // Load assets once; rooms are (re)built in _load_room().
  _hud.init();
  _dialogue.init();
  auto font = Resources::get<sf::Font>(param::font);
  _pause_shade.setSize({static_cast<float>(param::game_width), 
static_cast<float>(param::game_height)});
  _pause_shade.setFillColor(sf::Color(0, 0, 0, 170));
  _pause_title = sf::Text("Paused", *font, 72);
  centre_origin(_pause_title);
  _pause_title.setPosition(param::game_width / 2.f, 300.f);
  _pause_menu.set_items({"Resume", "Restart Game", "Settings", "Quit to Main Menu", "Quit Game"},
                        {param::game_width / 2.f, 600.f});
  _prompt.setFont(*font);
  _prompt.setCharacterSize(24);
  _prompt.setFillColor(sf::Color(255, 240, 190));
  _prompt.setOutlineThickness(2.f);
   _prompt.setOutlineColor(sf::Color::Black);
  ls::set_offset({0.f, param::hud_height});
  // Kenney Tiny Dungeon tileset for the map (LevelSystem tileset support).
  // Flat colours are still set as a fallback (spec: "could be fun to play with
  // just flat coloured shapes").
  ls::set_texture(Resources::get<sf::Texture>(param::tileset).get());
  // Mostly plain floor, some speckled, a few cracked stones (weights by repetition)
  std::vector<sf::IntRect> floor(9, tile_rect(sprites::floor_a));
  floor.push_back(tile_rect(sprites::floor_b));
  floor.push_back(tile_rect(sprites::floor_b));
  floor.push_back(tile_rect(sprites::floor_c));
  for (auto t : {ls::EMPTY, ls::START, ls::ENEMY, ls::BOSS, ls::CHEST, 
ls::NPC, ls::WAYPOINT}) {
    ls::set_tile_rects(t, floor);
  }
  ls::set_tile_rects(ls::WALL, {tile_rect(sprites::wall), 
tile_rect(sprites::wall), tile_rect(sprites::wall_b)});
  ls::set_tile_rects(ls::END, {tile_rect(sprites::door_open)});
}
void DungeonScene::unload() {
  _player.reset();
  _exit_blockers.clear();
  Scene::unload(); // destroys all entities -> their Box2D bodies
}
void DungeonScene::new_game() {
  PlayerData::reset();
  _paused = false;
  _needs_room_load = true;
}
void DungeonScene::on_enter() {
  Audio::play_music(param::music);
  if (_needs_room_load) {
    _load_room();
    _needs_room_load = false;
  }
}
// ------------------------------------------------------------ Building ----
void DungeonScene::_load_room() {
  // Clear the previous room
  _player.reset();
  _exit_blockers.clear();
  _entities.list.clear();
  _battle_enemy.reset();
  _paused = false;
  _uses_physics = true;
  _battle_cooldown = param::battle_cooldown;
  const RoomDef &room = _room();
  ls::load_level(std::string(param::level_folder) + room.file, 
param::tile_size);
  _spawn_player();
  _spawn_walls();
  // Enemies ('n' tiles take kinds from the room's pool, 'b' is the boss)
  const auto enemy_tiles = ls::find_tiles(ls::ENEMY);
  for (size_t i = 0; i < enemy_tiles.size(); ++i) {
    _spawn_enemy(enemy_tiles[i], room.enemy_pool[i % 
room.enemy_pool.size()]);
  }
  _boss_alive = false;
  if (room.boss) {
    for (const auto &t : ls::find_tiles(ls::BOSS)) {
      _spawn_enemy(t, *room.boss);
      _boss_alive = true;
    }
  }
  // Chests and the knight
  const auto chests = ls::find_tiles(ls::CHEST);
  for (size_t i = 0; i < chests.size() && i < room.chest_loot.size(); ++i) {
    _spawn_chest(chests[i], room.chest_loot[i]);
  }
  for (const auto &t : ls::find_tiles(ls::NPC)) _spawn_npc(t, 
room.npc_lines);
  _set_exit_locked(_boss_alive); // GDD rule 4
  if (!PlayerData::intro_seen) { // GDD: "Instruction windows" at the start
    PlayerData::intro_seen = true;
     _dialogue.show({"Move with " + 
Input::key_name(Input::get_key(Action::Up)) +
                        Input::key_name(Input::get_key(Action::Left)) +
                        Input::key_name(Input::get_key(Action::Down)) +
                        Input::key_name(Input::get_key(Action::Right)) + " or the D-pad.","Press " + Input::key_name(Input::get_key(Action::Interact)) +
                        " to open chests, talk, or use the selected item.",
                    "Mouse wheel (or LB/RB) changes the selected slot in your bag.",
                    "Touch an enemy to start a turn-based fight. Find the exit!"});
  }
  _hud.show_message(room.name, 2.f);
}
void DungeonScene::_spawn_player() {
  _player = make_entity();
  _player->add_tag("player");
  _player->set_position(ls::get_start_position());
  auto sprite = _player->add_component<SpriteComponent>(param::tileset, 
tile_rect(sprites::wizard));
  sprite->set_scale(param::sprite_scale);
  _player->add_component<PlayerPhysicsComponent>(param::player_radius, 
param::player_speed);
}
void DungeonScene::_spawn_walls() {
  // Lab 7-2: one static body per group of wall tiles, not one per tile.
  for (const auto &rect : ls::get_groups(ls::WALL)) {
    auto e = make_entity();
    const sf::Vector2f size(rect.size.x * param::tile_size, rect.size.y * 
param::tile_size);
    e->set_position(ls::get_tile_position(rect.top_left) + size * 0.5f);
    e->add_component<StaticColliderComponent>(size);
  }
  // Invisible boundary just outside the map, so nothing can leave the room
  // through an open exit gap (GDD rule 2: "Doors are the only way out").
  const float w = ls::get_width() * param::tile_size, h = ls::get_height() * 
param::tile_size;
  const sf::Vector2f o = ls::get_offset();
  const sf::Vector2f centres[] = {{o.x + w / 2.f, o.y - 32.f}, {o.x + w / 
    2.f, o.y + h + 32.f},
                                  {o.x - 32.f, o.y + h / 2.f}, {o.x + w + 
32.f, o.y + h / 2.f}};
  const sf::Vector2f sizes[] = {{w + 128.f, 64.f}, {w + 128.f, 64.f}, {64.f, 
h + 128.f}, {64.f, h + 128.f}};
  for (int i = 0; i < 4; ++i) {
    auto e = make_entity();
    e->set_position(centres[i]);
    e->add_component<StaticColliderComponent>(sizes[i]);
  }
}
void DungeonScene::_spawn_enemy(const sf::Vector2i &tile, EnemyKind kind) {
  const EnemyDef &def = enemy_def(kind);
  auto e = make_entity();
  e->add_tag("enemy");
  e->set_position(ls::get_tile_center(tile));
  auto sprite = e->add_component<SpriteComponent>(param::tileset, 
tile_rect(def.sprite));
  sprite->set_scale(param::sprite_scale * (def.is_boss ? 1.4f : 1.f)); // bosses are bigger
  auto phys = e->add_component<PhysicsComponent>(true);
  phys->create_circle_shape(def.radius, 4.f, 0.f, 0.f);
  e->add_component<CombatStatsComponent>(def);
  e->add_component<PathfindingComponent>(def.speed);
  // Lab 9 state machine
  auto sm = e->add_component<StateMachineComponent>();
  if (def.is_boss) {
    sm->add_state("idle", std::make_shared<GuardState>(_player.get(), 
def.detect_range));
    auto label = e->add_component<TextComponent>(param::font, def.name, 22);
    label->set_offset({0.f, -def.radius - 28.f});
    label->get_text().setFillColor(sf::Color(255, 200, 200));
    label->get_text().setOutlineThickness(3.f);
    label->get_text().setOutlineColor(sf::Color(30, 15, 20));
  } else {
    sm->add_state("idle", std::make_shared<WanderState>(_player.get(), tile, 
def.detect_range));
  }
  sm->add_state("chase", std::make_shared<ChaseState>(_player.get(), 
def.detect_range));
  sm->change_state("idle");
}
void DungeonScene::_spawn_chest(const sf::Vector2i &tile, const Item &item) {
  auto e = make_entity();
  e->add_tag("chest");
  e->set_position(ls::get_tile_center(tile));
  auto sprite = e->add_component<SpriteComponent>(param::tileset, 
tile_rect(sprites::chest_closed));
  sprite->set_scale(param::sprite_scale);
  sprite->set_layer(Renderer::WORLD);
  e->add_component<StaticColliderComponent>(sf::Vector2f(48.f, 40.f));
  auto inter = e->add_component<InteractableComponent>
(InteractableComponent::Kind::Chest);
  inter->contents.push_back(item);
}
void DungeonScene::_spawn_npc(const sf::Vector2i &tile, const 
std::vector<std::string> &lines) {
  auto e = make_entity();
  e->add_tag("npc");
  e->set_position(ls::get_tile_center(tile));
  auto sprite = e->add_component<SpriteComponent>(param::tileset, 
tile_rect(sprites::knight));
  sprite->set_scale(param::sprite_scale);
  sprite->get_sprite().setColor(sf::Color(255, 210, 210)); // a little pale - he's wounded
  e->add_component<StaticColliderComponent>(sf::Vector2f(44.f, 52.f));
  auto label = e->add_component<TextComponent>(param::font, "Wounded Knight", 
20);
  label->set_offset({0.f, -48.f});
  label->get_text().setOutlineThickness(3.f);
  label->get_text().setOutlineColor(sf::Color(30, 15, 20));
  auto inter = e->add_component<InteractableComponent>
(InteractableComponent::Kind::Npc);
  inter->lines = lines.empty() ? std::vector<std::string>{"Wounded Knight: Keep going..."} : lines;
}
void DungeonScene::_set_exit_locked(bool locked) {
  _exit_blockers.clear(); // removes old blocker entities from this list...
  for (auto &e : _entities.list) {
    if (e->has_tag("exit_blocker")) e->set_for_delete(); // ...and from the scene
  }
   ls::set_color(ls::END, locked ? sf::Color(150, 40, 40) : sf::Color(200, 
160, 60));
  ls::set_tile_rects(ls::END, {tile_rect(locked ? sprites::door_locked : 
sprites::door_open)});
  if (!locked) return;
  for (const auto &t : ls::find_tiles(ls::END)) { // a locked door is a wall
    auto e = make_entity();
    e->add_tag("exit_blocker");
    e->set_position(ls::get_tile_center(t));
    e->add_component<StaticColliderComponent>(sf::Vector2f(param::tile_size, 
param::tile_size));
    _exit_blockers.push_back(e);
  }
}
// ------------------------------------------------------------ Gameplay ----
void DungeonScene::update(const float &dt) {
  if (_paused) {
    _update_pause();
    return; // nothing else moves while paused
  }
  if (Input::was_pressed(Action::Menu) && !_dialogue.is_open()) {
    _paused = true;
    _uses_physics = false; // freeze the Box2D world while paused
    _pause_menu.set_selected(0);
    if (auto p = _player->get_component<PlayerPhysicsComponent>()) p->set_input_enabled(false);
    return;
  }
  // If a dialogue was open at the start of this frame, the Interact press
  // belongs to the dialogue (closing it must not also open a chest).
  const bool was_talking = _dialogue.is_open();
  _dialogue.update();
  const bool talking = was_talking || _dialogue.is_open();
  _player->get_component<PlayerPhysicsComponent>()->set_input_enabled(!talking);
  if (!talking) {
    if (Input::was_pressed(Action::NextItem)) PlayerData::select_next(+1);
    if (Input::was_pressed(Action::PrevItem)) PlayerData::select_next(-1);
    if (Input::was_pressed(Action::Interact)) _handle_interact();
  }
   // Freeze enemies while reading, so you can't be ambushed mid-dialogue.
  for (auto &e : _entities.find("enemy")) {
    e->set_alive(!talking);
    if (talking) ai_move(e.get(), {0.f, 0.f}, dt);
  }
  Scene::update(dt); // update all entities (components)
  // Face the direction of travel (flip the sprite horizontally).
  for (auto &e : _entities.list) {
    auto phys = e->get_component<PhysicsComponent>();
    auto sprite = e->get_component<SpriteComponent>();
    if (!phys || !sprite || (!e->has_tag("player") && !e->has_tag("enemy"))) 
continue;
    const float vx = phys->get_velocity().x;
    if (vx < -5.f) sprite->set_flip_x(true);
    else if (vx > 5.f) sprite->set_flip_x(false);
  }
  // Interaction prompt
  _prompt.setString("");
  for (const auto &tag : {"chest", "npc"}) {
    for (auto &e : _entities.find(tag)) {
      if (math::distance(e->get_position(), _player->get_position()) < 
param::interact_range) {
        const bool chest = std::string(tag) == "chest";
        if (chest && e->get_component<InteractableComponent>()->contents.empty()) continue;
        _prompt.setString("[" + 
Input::key_name(Input::get_key(Action::Interact)) + "] " +
                          (chest ? "Open chest" : "Talk"));
        centre_origin(_prompt);
        _prompt.setPosition(e->get_position() + sf::Vector2f(0.f, 46.f));
      }
    }
  }
  // Battle trigger: touching an enemy (GDD procedures: "challenge enemies")
  if (_battle_cooldown > 0.f) _battle_cooldown -= dt;
  if (_battle_cooldown <= 0.f && !talking) {
    for (auto &e : _entities.find("enemy")) {
      const float r = e->get_component<CombatStatsComponent>()
      ->get_def().radius;
      if (math::distance(e->get_position(), _player->get_position()) <
          r + param::player_radius + param::battle_trigger_padding) {
        request_battle(e);
        break;
      }
    }
  }
  // Reaching an unlocked exit tile -> next room (GDD rule 3)
  if (!_boss_alive && ls::get_tile_at(_player->get_position()) == ls::END) {
    _next_room();
  }
  _hud.update(_room().name, dt);
}
void DungeonScene::request_battle(const std::shared_ptr<Entity> &enemy) {
  _battle_enemy = enemy;
  // Stop everything so nothing drifts while the battle scene is active.
  _player->get_component<PlayerPhysicsComponent>()->set_velocity({0.f, 0.f});
  for (auto &e : _entities.find("enemy")) ai_move(e.get(), {0.f, 0.f}, 0.f);
  Scenes::battle->begin(enemy->get_component<CombatStatsComponent>()
->get_def());
  GameSystem::set_active_scene(Scenes::battle);
}
void DungeonScene::on_battle_won() {
  if (auto e = _battle_enemy.lock()) {
    if (e->get_component<CombatStatsComponent>()->get_def().is_boss) {
      bool other_boss = false;
      for (auto &o : _entities.find("enemy")) {
        if (o != e && o->get_component<CombatStatsComponent>()
->get_def().is_boss) other_boss = true;
      }
      if (!other_boss) {
        _boss_alive = false;
        _set_exit_locked(false);
        _hud.show_message("The way forward is open!", 3.f);
      }
    }
    e->set_for_delete();
  }
    _battle_enemy.reset();
  _battle_cooldown = param::battle_cooldown;
}
void DungeonScene::_next_room() {
  const auto &lvls = levels();
  PlayerData::room++;
  if (PlayerData::room >= static_cast<int>(lvls[static_cast<size_t>
(PlayerData::level)].rooms.size())) {
    PlayerData::room = 0;
    PlayerData::level++;
  }
  if (PlayerData::level >= static_cast<int>(lvls.size())) {
    // No more rooms (the final room has no exit, so normally the final boss
    // battle ends the game first).
    Scenes::end->set_result(true);
    GameSystem::set_active_scene(Scenes::end);
    _needs_room_load = true;
    return;
  }
  _load_room();
}
void DungeonScene::_handle_interact() {
  // Closest interactable in range
  std::shared_ptr<Entity> best;
  float best_d = param::interact_range;
  for (const auto &tag : {"chest", "npc"}) {
    for (auto &e : _entities.find(tag)) {
      const float d = math::distance(e->get_position(), _player
->get_position());
      if (d < best_d) {
        best_d = d;
        best = e;
      }
    }
  }
  if (!best) {
    _use_selected_item();
    return;
  }
  auto inter = best->get_component<InteractableComponent>();
  if (inter->get_kind() == InteractableComponent::Kind::Npc) {
     _dialogue.show(inter->lines);
    return;
  }
  // Chest (GDD rules 5 & 6)
  if (inter->contents.empty()) {
    _hud.show_message("The chest is empty.");
    return;
  }
  const Item item = inter->contents.back();
  if (PlayerData::add_item(item)) {
    inter->contents.pop_back();
    _hud.show_message("Found: " + item.name);
    Audio::play_sound(param::sfx_select, 0.8f);
  } else {
    // Bag full: leave the selected item behind in the chest, take the new one.
    auto &slot = PlayerData::bag[static_cast<size_t>(PlayerData::selected)];
    const Item left = *slot;
    slot = item;
    inter->contents.back() = left;
    _hud.show_message("Bag full! Left " + left.name + " for " + item.name, 
3.5f);
    Audio::play_sound(param::sfx_select, 0.6f);
  }
  if (inter->contents.empty()) {
    best->get_component<SpriteComponent>()
->set_frame(tile_rect(sprites::chest_open));
  }
}
void DungeonScene::_use_selected_item() {
  auto &slot = PlayerData::bag[static_cast<size_t>(PlayerData::selected)];
  if (!slot) return;
  if (slot->type == ItemType::RedPotion) {
    if (PlayerData::health >= PlayerData::max_health) {
      _hud.show_message("Already at full health.");
      return;
    }
    PlayerData::health = std::min(PlayerData::max_health, PlayerData::health 
+ param::red_potion_heal);
    slot.reset();
    Audio::play_sound(param::sfx_drink);
    _hud.show_message("You drink the red potion.");
     } else if (slot->type == ItemType::Weapon) {
    _hud.show_message(slot->name + " - " + std::to_string(slot->power) + " damage");
  } else {
    _hud.show_message("Save that potion for a fight.");
  }
}
void DungeonScene::_update_pause() {
  const int chosen = _pause_menu.update();
  if (Input::was_pressed(Action::Menu) || chosen == 0) {
    _paused = false;
  } else if (chosen == 1) { // restart (coursework: "restart game")
    new_game();
    _load_room();
    _needs_room_load = false;
  } else if (chosen == 2) {
    Scenes::settings->set_return_scene(Scenes::dungeon);
    GameSystem::set_active_scene(Scenes::settings);
  } else if (chosen == 3) { // quit to menu (coursework)
    _paused = false;
    _needs_room_load = true;
    GameSystem::set_active_scene(Scenes::menu);
  } else if (chosen == 4) {
    GameSystem::quit();
  }
  if (!_paused) {
    _uses_physics = true;
    if (_player) _player->get_component<PlayerPhysicsComponent>()
->set_input_enabled(true);
  }
}
void DungeonScene::render() {
  ls::render(Renderer::get_window()); // Lab 5 PacMan 3: ls::render(Renderer::get_window())
  Scene::render();
  _hud.render();
  if (!_prompt.getString().isEmpty() && !_paused) Renderer::queue(&_prompt, 
Renderer::UI);
  _dialogue.render();
  if (_paused) {
    Renderer::queue(&_pause_shade, Renderer::OVERLAY);
    Renderer::queue(&_pause_title, Renderer::OVERLAY);
_pause_menu.render(Renderer::OVERLAY);
}
}