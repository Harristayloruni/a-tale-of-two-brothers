// scene_battle.cpp - turn-based fights.
// GDD rules 7-9: turn-based, one action per turn, Attack / Heal (red) /
// Power (blue) / Extra (green); potions are used up when drunk.
//
// Engine features used:
//  - Lab 9 "State Machines": the battle flow is a StateMachineComponent on a
//    controller entity with states player_turn -> enemy_turn -> ... ->
//    victory / defeat. (This is also a ready-made state model for the report.)
//  - Lab 9 "Decision Trees": bosses choose their move with a decision tree:
//        low health and heals left?  -> heal
//        otherwise random of { attack, attack, heavy attack }
#include "ai_cmps.hpp"
#include "audio.hpp"
#include "decision_tree.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "scenes.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
using param = Parameters;
namespace {
std::default_random_engine &rng() {
  static std::random_device rd;
  static std::default_random_engine e(rd());
  return e;
}
int roll(int base, int spread) {
  std::uniform_int_distribution<int> d(-spread, spread);
  return std::max(1, base + d(rng()));
}
// ------------------------------------------------------- Battle states ----
class PlayerTurnState : public State {
public:
  explicit PlayerTurnState(BattleScene *b) : _b(b) {}
  void on_enter(Entity *) override {
    _b->actions_left = 1;
    _b->log("Your turn - choose an action.");
  }
  void execute(Entity *owner, const float &) override {
    if (!_b->player_menu()) return; // nothing chosen yet
    auto sm = owner->get_component<StateMachineComponent>();
    if (_b->enemy_dead()) sm->change_state("victory");
    else if (_b->actions_left <= 0) sm->change_state("enemy_turn");
  }
private:
  BattleScene *_b;
};
class EnemyTurnState : public State {
public:
  explicit EnemyTurnState(BattleScene *b) : _b(b) {}
  void on_enter(Entity *) override { _b->timer = 0.9f; } // short pause so the turn is readable
  void execute(Entity *owner, const float &dt) override {
    _b->timer -= dt;
    if (_b->timer > 0.f) return;
    _b->enemy_act();
    auto sm = owner->get_component<StateMachineComponent>();
    sm->change_state(_b->player_dead() ? "defeat" : "player_turn");
     }
private:
  BattleScene *_b;
};
class EndState : public State { // victory or defeat
public:
  EndState(BattleScene *b, bool won) : _b(b), _won(won) {}
  void on_enter(Entity *) override { _b->timer = 1.0f; }
  void execute(Entity *, const float &dt) override {
    _b->timer -= dt;
    if (_b->timer > 0.f) return;
    if (Input::any_pressed() || _b->timer < -2.5f) {
      if (_won) _b->finish_victory();
      else _b->finish_defeat();
    }
  }
private:
  BattleScene *_b;
  bool _won;
};
} // namespace
// ================================================================ Scene ====
void BattleScene::load() {
  auto font = Resources::get<sf::Font>(param::font);
  _floor.setSize({static_cast<float>(param::game_width), 420.f});
  _floor.setPosition(0.f, 200.f);
  _floor.setFillColor(sf::Color(34, 28, 44));
  _panel.setSize({static_cast<float>(param::game_width), 380.f});
  _panel.setPosition(0.f, param::game_height - 380.f);
  _panel.setFillColor(sf::Color(18, 14, 26));
  for (auto *bar : {&_enemy_hp_back, &_player_hp_back}) {
    bar->setSize({460.f, 26.f});
    bar->setFillColor(sf::Color(60, 20, 25));
    bar->setOutlineThickness(2.f);
    bar->setOutlineColor(sf::Color(180, 160, 150));
  }
  _player_hp_back.setPosition(200.f, 140.f);
   _enemy_hp_back.setPosition(param::game_width - 660.f, 140.f);
  _player_hp_fill.setPosition(_player_hp_back.getPosition());
  _enemy_hp_fill.setPosition(_enemy_hp_back.getPosition());
  _player_hp_fill.setFillColor(sf::Color(210, 50, 60));
  _enemy_hp_fill.setFillColor(sf::Color(230, 140, 40));
  for (auto *t : {&_player_name, &_enemy_name}) {
    t->setFont(*font);
    t->setCharacterSize(30);
    t->setFillColor(sf::Color(235, 220, 190));
  }
  _player_name.setPosition(200.f, 90.f);
  _enemy_name.setPosition(param::game_width - 660.f, 90.f);
  _log_text.setFont(*font);
  _log_text.setCharacterSize(28);
  _log_text.setFillColor(sf::Color(210, 205, 225));
  _log_text.setPosition(860.f, param::game_height - 350.f);
  _turn_text.setFont(*font);
  _turn_text.setCharacterSize(40);
  _turn_text.setFillColor(sf::Color(255, 220, 120));
  _actions.set_items({"Attack", "Heal", "Power", "Extra"},
                     {400.f, param::game_height - 200.f}, 34, 62.f, 640.f);
}
void BattleScene::unload() {
  _controller.reset();
  _enemy_visual.reset();
  _player_visual.reset();
  _boss_brain.reset();
  Scene::unload();
}
void BattleScene::begin(const EnemyDef &enemy) {
  if (!is_loaded()) { // begin() can be called before the first activation
    load();
  }
  _entities.list.clear();
  _def = enemy;
  _enemy_hp = enemy.max_health;
  _enemy_heals = enemy.heals;
  _power_ready = false;
  _log_lines.clear();
  _shake = 0.f;
    _actions.set_selected(0);
  // Visuals are entities with ShapeComponents (Lab 5 ECM)
  _player_visual = make_entity();
  _player_visual->set_position({430.f, 410.f});
  auto ps = _player_visual->add_component<SpriteComponent>(param::tileset, 
tile_rect(sprites::wizard));
  ps->set_scale(10.f);
  _enemy_visual = make_entity();
  _enemy_visual->set_position({param::game_width - 430.f, 410.f});
  auto es = _enemy_visual->add_component<SpriteComponent>(param::tileset, 
tile_rect(enemy.sprite));
  es->set_scale(enemy.is_boss ? 14.f : 10.f);
  es->set_flip_x(true); // face the wizard
  // Lab 9 decision tree for bosses
  if (enemy.is_boss) {
    auto heal = std::make_shared<ActionNode>([this](Entity *) { 
_enemy_heal(); });
    auto attack = std::make_shared<ActionNode>([this](Entity *) { 
_enemy_attack(1.f, "strikes"); });
    auto heavy = std::make_shared<ActionNode>([this](Entity *) { 
_enemy_attack(1.6f, "unleashes a HEAVY blow"); });
    auto choose_attack = std::make_shared<RandomMultiDecision>(
        std::vector<std::shared_ptr<DecisionTreeNode>>{attack, attack, 
heavy});
    _boss_brain = std::make_shared<ConditionDecision>(
        [this](Entity *) { return _enemy_hp < _def.max_health * 35 / 100 && 
_enemy_heals > 0; },
        heal, choose_attack);
  } else {
    _boss_brain.reset();
  }
  // Lab 9 state machine for the turn flow
  _controller = make_entity();
  auto sm = _controller->add_component<StateMachineComponent>();
  sm->add_state("player_turn", std::make_shared<PlayerTurnState>(this));
  sm->add_state("enemy_turn", std::make_shared<EnemyTurnState>(this));
  sm->add_state("victory", std::make_shared<EndState>(this, true));
  sm->add_state("defeat", std::make_shared<EndState>(this, false));
   log(enemy.is_boss ? enemy.name + " blocks your path!" : "A " + enemy.name + 
" attacks!");
  sm->change_state("player_turn");
}
void BattleScene::_refresh_menu() {
  _actions.set_item_text(0, "Attack  (" + 
std::to_string(PlayerData::attack_damage()) + " dmg" +
                                (_power_ready ? " x2" : "") + ")");
  _actions.set_item_text(1, "Heal    red x" + 
std::to_string(PlayerData::count(ItemType::RedPotion)));
  _actions.set_item_text(2, "Power   blue x" + 
std::to_string(PlayerData::count(ItemType::BluePotion)));
  _actions.set_item_text(3, "Extra   green x" + 
std::to_string(PlayerData::count(ItemType::GreenPotion)));
}
bool BattleScene::player_menu() {
  _refresh_menu();
  switch (_actions.update()) {
  case 0:
    _attack();
    --actions_left;
    return true;
  case 1:
    if (!PlayerData::consume(ItemType::RedPotion)) {
      log("No red potions left!");
      return false;
    }
    PlayerData::health = std::min(PlayerData::max_health, PlayerData::health 
+ param::red_potion_heal);
    Audio::play_sound(param::sfx_drink);
    log("You drink a red potion and recover " + 
std::to_string(param::red_potion_heal) + " HP.");
    --actions_left;
    return true;
  case 2:
    if (!PlayerData::consume(ItemType::BluePotion)) {
      log("No blue potions left!");
      return false;
    }
    _power_ready = true;
    Audio::play_sound(param::sfx_drink, 0.8f);
     log("Power surges through you - your next attack deals double damage.");
    --actions_left;
    return true;
  case 3:
    if (!PlayerData::consume(ItemType::GreenPotion)) {
      log("No green potions left!");
      return false;
    }
    Audio::play_sound(param::sfx_drink, 1.3f);
    log("Time slows... you get an extra action this turn!");
    actions_left += 1; // drinking costs nothing extra: you still have an action, plus one more
    return true;
  default:
    return false;
  }
}
void BattleScene::_attack() {
  const float mult = _power_ready ? param::blue_potion_multiplier : 1.f;
  const int dmg = roll(static_cast<int>(PlayerData::attack_damage() * mult), 
2);
  _power_ready = false;
  _enemy_hp = std::max(0, _enemy_hp - dmg);
  Audio::play_sound(param::sfx_hit, 1.5f);
  log("You hit the " + _def.name + " for " + std::to_string(dmg) + " damage.");
  _shake = 0.25f;
}
void BattleScene::enemy_act() {
  if (_boss_brain) _boss_brain->make_decision(_enemy_visual.get()); // decision tree
  else _enemy_attack(1.f, "bites");
}
void BattleScene::_enemy_attack(float multiplier, const std::string &verb) {
  const int dmg = roll(static_cast<int>(static_cast<float>(_def.damage) * 
multiplier), 2);
  PlayerData::health = std::max(0, PlayerData::health - dmg);
  Audio::play_sound(param::sfx_hit); // GDD: "oof" when damage is taken
  log("The " + _def.name + " " + verb + " - you take " + std::to_string(dmg) 
+ " damage.");
 _shake = -0.25f;
}
void BattleScene::_enemy_heal() {
  --_enemy_heals;
  const int amount = _def.max_health / 4;
  _enemy_hp = std::min(_def.max_health, _enemy_hp + amount);
  Audio::play_sound(param::sfx_drink, 0.7f);
  log(_def.name + " drinks a dark potion and heals " + std::to_string(amount) 
+ "!");
}
void BattleScene::log(const std::string &line) {
  _log_lines.push_back(line);
  while (_log_lines.size() > 6) _log_lines.pop_front();
  std::string all;
  for (const auto &l : _log_lines) all += l + "\n";
  _log_text.setString(all);
}
bool BattleScene::enemy_dead() const { return _enemy_hp <= 0; }
bool BattleScene::player_dead() const { return PlayerData::health <= 0; }
void BattleScene::finish_victory() {
  Scenes::dungeon->on_battle_won();
  if (_def.kind == EnemyKind::EvilWizard) { // GDD win condition
    Scenes::end->set_result(true);
    Scenes::dungeon->new_game();
    GameSystem::set_active_scene(Scenes::end);
  } else {
    GameSystem::set_active_scene(Scenes::dungeon);
  }
}
void BattleScene::finish_defeat() { // GDD lose condition: health reaches 0
  Scenes::end->set_result(false);
  Scenes::dungeon->new_game();
  GameSystem::set_active_scene(Scenes::end);
}
void BattleScene::update(const float &dt) {
  // Debug keys for play-testing (only when the TTB_DEBUG environment variable
   // is set): F5 = wizard on 1 HP, F6 = enemy on 1 HP.
  static const bool debug_keys = std::getenv("TTB_DEBUG") != nullptr;
  if (debug_keys && sf::Keyboard::isKeyPressed(sf::Keyboard::F5)) 
PlayerData::health = 1;
  if (debug_keys && sf::Keyboard::isKeyPressed(sf::Keyboard::F6)) _enemy_hp = 
1;
  Scene::update(dt); // runs the state machine
  // Health bars + names
  _player_hp_fill.setSize({_player_hp_back.getSize().x * std::clamp(
      static_cast<float>(PlayerData::health) / static_cast<float>
(PlayerData::max_health), 0.f, 1.f),
                           _player_hp_back.getSize().y});
  _enemy_hp_fill.setSize({_enemy_hp_back.getSize().x * std::clamp(
      static_cast<float>(_enemy_hp) / static_cast<float>(std::max(1, 
_def.max_health)), 0.f, 1.f),
                          _enemy_hp_back.getSize().y});
  _player_name.setString("Wizard  " + std::to_string(PlayerData::health) + 
"/" +
                         std::to_string(PlayerData::max_health));
  _enemy_name.setString(_def.name + "  " + std::to_string(_enemy_hp) + "/" + 
std::to_string(_def.max_health));
  const std::string state = _controller ? _controller
->get_component<StateMachineComponent>()->current_state() : "";
  if (state == "player_turn") _turn_text.setString("YOUR TURN" + 
std::string(actions_left > 1 ? "  (2 actions)" : ""));
  else if (state == "enemy_turn") _turn_text.setString("ENEMY TURN");
  else if (state == "victory") _turn_text.setString("VICTORY!  press any key");
  else if (state == "defeat") _turn_text.setString("DEFEATED...  press any key");
  centre_origin(_turn_text);
  _turn_text.setPosition(param::game_width / 2.f, 60.f);
  // Hit shake: positive = enemy was hit, negative = player was hit
  if (_shake != 0.f) {
    const float s = std::abs(_shake);
    const float off = std::sin(s * 80.f) * 12.f * (s / 0.25f);
    if (_shake > 0.f) _enemy_visual->set_position({param::game_width - 430.f 
+ off, 410.f});
    else _player_visual->set_position({430.f + off, 410.f});
    _shake = _shake > 0.f ? std::max(0.f, _shake - dt) : std::min(0.f, _shake
        + dt);
}
if (enemy_dead()) {
_enemy_visual->get_component<SpriteComponent>()
->get_sprite().setColor(sf::Color(70, 70, 70, 160));
}
}
void BattleScene::render() {
Renderer::queue(&_floor, Renderer::BACKGROUND);
Renderer::queue(&_panel, Renderer::UI);
Scene::render();
Renderer::queue(&_player_hp_back, Renderer::UI);
Renderer::queue(&_player_hp_fill, Renderer::UI);
Renderer::queue(&_enemy_hp_back, Renderer::UI);
Renderer::queue(&_enemy_hp_fill, Renderer::UI);
Renderer::queue(&_player_name, Renderer::UI);
Renderer::queue(&_enemy_name, Renderer::UI);
Renderer::queue(&_log_text, Renderer::UI);
Renderer::queue(&_turn_text, Renderer::UI);
_actions.render(Renderer::UI);
}