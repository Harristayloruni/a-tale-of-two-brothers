// game_data.cpp - see game_data.hpp
#include "game_data.hpp"
#include "game_parameters.hpp"
#include <algorithm>
using param = Parameters;
// ------------------------------------------------------------------ Items ----
sf::IntRect tile_rect(int index) {
const int t = param::tileset_tile;
return {(index % param::tileset_columns) * t, (index / 
param::tileset_columns) * t, t, t};
}
Item items::wooden_staff() { return {ItemType::Weapon, "Wooden Staff", 10, sf::Color(150, 100, 50), 129}; }
Item items::ember_staff() { return {ItemType::Weapon, "Ember Staff", 16, sf::Color(240, 110, 40), 130}; }
Item items::knight_sword() { return {ItemType::Weapon, "Knight's Sword", 22, sf::Color(200, 210, 230), 104}; }
Item items::red_potion() { return {ItemType::RedPotion, "Red Potion (Heal)", 0, sf::Color(220, 40, 50), 115}; }
Item items::blue_potion() { return {ItemType::BluePotion, "Blue Potion (Power)", 0, sf::Color(50, 110, 240), 116}; }
Item items::green_potion() { return {ItemType::GreenPotion, "Green Potion (Extra)", 0, sf::Color(60, 200, 90), 114}; }
// ---------------------------------------------------------------- Enemies ----
const EnemyDef &enemy_def(EnemyKind kind) {
// Starter balance values - tune them from playtesting.
// name, hp, dmg, speed, detect, radius, colour, boss, heals, sprite
static const EnemyDef rat{EnemyKind::Rat, "Rat", 24, 5, 140.f, 260.f, 22.f, 
sf::Color(140, 120, 110), false, 0, 123};
static const EnemyDef bat{EnemyKind::Bat, "Bat", 18, 7, 200.f, 320.f, 22.f, 
sf::Color(110, 70, 140), false, 0, 120};
static const EnemyDef ghost{EnemyKind::Ghost, "Ghost", 34, 9, 120.f, 380.f, 
22.f, sf::Color(200, 220, 255), false, 0, 121};
static const EnemyDef cyclops{EnemyKind::Cyclops, "Cyclops", 80, 10, 110.f, 
300.f, 30.f, sf::Color(90, 160, 80), true, 1, 109};
static const EnemyDef wizard{EnemyKind::EvilWizard, "The Evil Wizard", 130, 
13, 130.f, 420.f, 30.f, sf::Color(170, 30, 60), true, 2, 111};
  switch (kind) {
  case EnemyKind::Rat: return rat;
  case EnemyKind::Bat: return bat;
  case EnemyKind::Ghost: return ghost;
  case EnemyKind::Cyclops: return cyclops;
  default: return wizard;
  }
}
// ----------------------------------------------------------- Rooms/levels ----
const std::vector<LevelDef> &levels() {
  // GDD plans 5 levels, each ending in a boss, then the final boss. This
  // starter has level 1 (two rooms + Cyclops) and the final level. Add more
  // LevelDefs/rooms here - no other code needs to change.
  static const std::vector<LevelDef> data = {
      {"Level 1 - The Upper Dungeon",
       {
           {"level1_room1.txt",
            "Entrance Hall",
            {EnemyKind::Rat, EnemyKind::Rat, EnemyKind::Bat},
            std::nullopt,
            {items::red_potion(), items::ember_staff()},
            {"Wounded Knight: ...you came for your brother, didn't you?",
             "He went deeper months ago. Something down there changed him.",
             "Your bag holds only six things. Choose what you carry wisely.",
             "Red potions heal. Blue ones double your next strike.",
             "Green ones... give you time for one more action. Good luck."}},
           {"level1_room2.txt",
            "Cyclops Den",
            {EnemyKind::Bat, EnemyKind::Rat},
            EnemyKind::Cyclops,
            {items::blue_potion(), items::green_potion(), 
items::red_potion()},
            {}},
       }},
      {"Final Level - The Brother's Sanctum",
       {
           {"level3_room3.txt",
            "The Sanctum",
            {EnemyKind::Ghost},
             EnemyKind::EvilWizard,
            {items::knight_sword(), items::red_potion()},
            {}},
       }},
  };
  return data;
}
// ------------------------------------------------- Player state for a run ----
int PlayerData::health = param::player_max_health;
int PlayerData::max_health = param::player_max_health;
std::array<std::optional<Item>, 6> PlayerData::bag;
int PlayerData::selected = 0;
int PlayerData::level = 0;
int PlayerData::room = 0;
bool PlayerData::intro_seen = false;
void PlayerData::reset() {
  health = max_health = param::player_max_health;
  bag.fill(std::nullopt);
  bag[0] = items::wooden_staff();
  bag[1] = items::red_potion();
  selected = 0;
  level = 0;
  room = 0;
  intro_seen = false;
}
int PlayerData::count(ItemType type) {
  return static_cast<int>(std::count_if(bag.begin(), bag.end(), [type](const 
std::optional<Item> &i) {
    return i && i->type == type;
  }));
}
bool PlayerData::has_space() {
  return std::any_of(bag.begin(), bag.end(), [](const std::optional<Item> &i) 
{ return !i; });
}
bool PlayerData::add_item(const Item &item) {
  for (auto &slot : bag) {
     if (!slot) {
      slot = item;
      return true;
    }
  }
  return false; // GDD rule 6: bag full -> the player must leave something behind
}
bool PlayerData::consume(ItemType type) {
  // Prefer the selected slot, otherwise the first matching item.
  if (bag[static_cast<size_t>(selected)] && bag[static_cast<size_t>
(selected)]->type == type) {
    bag[static_cast<size_t>(selected)].reset();
    return true;
  }
  for (auto &slot : bag) {
    if (slot && slot->type == type) {
      slot.reset();
      return true;
    }
  }
  return false;
}
int PlayerData::attack_damage() {
  int best = param::base_attack;
  for (const auto &slot : bag) {
    if (slot && slot->type == ItemType::Weapon) best = std::max(best, slot -> power);
  }
  return best;
}
void PlayerData::select_next(int direction) {
  selected = (selected + direction + param::inventory_slots) % 
param::inventory_slots;
}