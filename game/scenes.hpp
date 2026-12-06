// scenes.hpp
// All scenes of the game, matching the GDD screen flowchart:
//   Main menu -> (Settings) -> Dungeon rooms <-> Battle -> Win / Game over
// Pattern from Lab 4 "Tile Engine 1" / Lab 5 "PacMan 1": scenes inherit from
// Scene and are stored as static shared pointers in a Scenes struct.
#pragma once
#include "ecm.hpp"
#include "engine.hpp"
#include "game_data.hpp"
#include "settings.hpp"
#include "ui.hpp"
#include <deque>
#include <memory>
#include <string>
#include <vector>
class DecisionTreeNode;
// ------------------------------------------------------------- Main menu ----
class MenuScene : public Scene {
public:
void load() override;
void update(const float &dt) override;
void render() override;
void on_enter() override;
private:
sf::Text _title, _subtitle, _controls;
MenuList _menu;
std::vector<sf::CircleShape> _decor;
sf::Sprite _good_brother, _evil_brother;
float _time = 0.f;
};
// -------------------------------------------------------------- Settings ----
// Coursework: remappable controls, controller support, resolution & window
// mode, saved to disk.
class SettingsScene : public Scene {
public:
  void load() override;
  void update(const float &dt) override;
  void render() override;
  void on_enter() override;
  void set_return_scene(const std::shared_ptr<Scene> &scene);
private:
  void _refresh_text();
  void _change(int row, int direction);
  sf::Text _title, _help;
  MenuList _menu;
  std::shared_ptr<Scene> _return_scene;
  std::vector<sf::Vector2u> _resolutions;
  size_t _res_index = 0;
  WindowMode _mode = WindowMode::Windowed;
  bool _vsync = true;
  bool _video_dirty = false;
};
// --------------------------------------------------------------- Dungeon ----
class DungeonScene : public Scene {
public:
  DungeonScene();
  void load() override;
  void unload() override;
  void update(const float &dt) override;
  void render() override;
  void on_enter() override;
  void new_game();                  // reset PlayerData and load the first room
  void on_battle_won();             // called by the battle scene
  void request_battle(const std::shared_ptr<Entity> &enemy);
private:
void _load_room();
  void _spawn_player();
  void _spawn_walls();
  void _spawn_enemy(const sf::Vector2i &tile, EnemyKind kind);
  void _spawn_chest(const sf::Vector2i &tile, const Item &item);
  void _spawn_npc(const sf::Vector2i &tile, const std::vector<std::string> 
&lines);
  void _set_exit_locked(bool locked);
  void _next_room();
  void _handle_interact();
  void _use_selected_item();
  void _update_pause();
  const RoomDef &_room() const;
  std::shared_ptr<Entity> _player;
  std::vector<std::shared_ptr<Entity>> _exit_blockers;
  std::weak_ptr<Entity> _battle_enemy;
  bool _boss_alive = false;
  bool _paused = false;
  bool _needs_room_load = true;
  float _battle_cooldown = 0.f;
  MenuList _pause_menu;
  sf::RectangleShape _pause_shade;
  sf::Text _pause_title, _prompt;
  DialogueBox _dialogue;
  Hud _hud;
};
// ---------------------------------------------------------------- Battle ----
// GDD rule 7: "Fights are turn-based. The player and the enemy take turns,
// and each turn is one action." Rule 8: Attack / Heal / Power / Extra.
// The turn flow is a Lab 9 state machine; boss turns use a Lab 9 decision tree.
class BattleScene : public Scene {
public:
  void load() override;
  void unload() override;
  void update(const float &dt) override;
  void render() override;
  void begin(const EnemyDef &enemy); // call before switching to this scene
  // Used by the battle states (scene_battle.cpp)
   bool player_menu();               // handles the action menu; true = action used
  void enemy_act();
  void log(const std::string &line);
  bool enemy_dead() const;
  bool player_dead() const;
  void finish_victory();
  void finish_defeat();
  int actions_left = 1;
  float timer = 0.f;
private:
  void _refresh_menu();
  void _attack();
  void _enemy_attack(float multiplier, const std::string &verb);
  void _enemy_heal();
  EnemyDef _def{};
  int _enemy_hp = 0;
  int _enemy_heals = 0;
  bool _power_ready = false;
  std::shared_ptr<Entity> _controller;   // holds the StateMachineComponent
  std::shared_ptr<Entity> _enemy_visual;
  std::shared_ptr<Entity> _player_visual;
  std::shared_ptr<DecisionTreeNode> _boss_brain;
  MenuList _actions;
  std::deque<std::string> _log_lines;
  sf::Text _log_text, _enemy_name, _player_name, _turn_text;
  sf::RectangleShape _floor, _panel;
  sf::RectangleShape _enemy_hp_back, _enemy_hp_fill, _player_hp_back, 
_player_hp_fill;
  float _shake = 0.f;
};
// ------------------------------------------------------------ Win / lose ----
class EndScene : public Scene {
public:
  void load() override;
  void update(const float &dt) override;
  void render() override;
  void set_result(bool won);
  private:
bool _won = false;
sf::Text _title, _body;
MenuList _menu;
};
// Lab 4/5: every scene reachable from anywhere through this struct.
struct Scenes {
static std::shared_ptr<MenuScene> menu;
static std::shared_ptr<SettingsScene> settings;
static std::shared_ptr<DungeonScene> dungeon;
static std::shared_ptr<BattleScene> battle;
static std::shared_ptr<EndScene> end;
};