// game_data.hpp
// Game content and the player's run state, taken from the GDD:
//  - Items: weapons + red/blue/green potions (GDD "Rules" 5, 8, 9)
//  - Enemies: rats, bats, ghosts, cyclopes; final boss the Evil Wizard
//    (GDD "Characters")
//  - Levels made of rooms, each level ends with a boss (GDD "Levels")
//  - Bag with 6 slots (GDD media list "Inventory System")
// This is starter content - add rooms/enemies/items here as the game grows.
#pragma once
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>

// ------------------------------------------------------------------ Items ---
enum class ItemType { Weapon, RedPotion, BluePotion, GreenPotion };

struct Item {
  ItemType type;
  std::string name;
  int power;        // weapon damage (potions use Parameters values)
  sf::Color colour; // used for text/fallback icons
  int sprite;       // tile index in the tileset
};

// Source rectangle of tile `index` in the tileset (Lab 3: setTextureRect).
sf::IntRect tile_rect(int index);

// Sprite indices for things that are not items/enemies.
namespace sprites {
constexpr int wizard = 84, knight = 96, chest_closed = 89, chest_open = 91;
constexpr int floor_a = 48, floor_b = 49, floor_c = 42, wall = 40, wall_b = 57;
constexpr int door_locked = 45, door_open = 33, boss_floor = 30;
} // namespace sprites

namespace items {
Item wooden_staff();
Item ember_staff();
Item knight_sword();
Item red_potion();
Item blue_potion();
Item green_potion();
} // namespace items

// ---------------------------------------------------------------- Enemies ---
enum class EnemyKind { Rat, Bat, Ghost, Cyclops, EvilWizard };

struct EnemyDef {
  EnemyKind kind;
  std::string name;
  int max_health;
  int damage;
  float speed;        // dungeon movement speed (px/s)
  float detect_range; // starts chasing the player inside this distance
  float radius;
  sf::Color colour;
  bool is_boss;
  int heals;          // bosses can heal in battle (decision tree)
  int sprite;         // tile index in the tileset
};

const EnemyDef &enemy_def(EnemyKind kind);

// ----------------------------------------------------------- Rooms/levels ---
struct RoomDef {
  std::string file; // in resources/levels/
  std::string name;
  std::vector<EnemyKind> enemy_pool;  // what an 'n' tile spawns
  std::optional<EnemyKind> boss;      // what a 'b' tile spawns
  std::vector<Item> chest_loot;       // one item per 'c' tile, in order
  std::vector<std::string> npc_lines; // the wounded knight's dialogue
};

struct LevelDef {
  std::string name;
  std::vector<RoomDef> rooms;
};

const std::vector<LevelDef> &levels();

// ------------------------------------------------- Player state for a run ---
// GDD: "game progress is not saved due to the short playthrough length", so
// this lives in memory only and reset() starts a new game.
struct PlayerData {
  PlayerData() = delete;
  static int health;
  static int max_health;
  static std::array<std::optional<Item>, 6> bag;
  static int selected; // hot bar slot
  static int level;
  static int room;
  static bool intro_seen;

  static void reset();
  static int count(ItemType type);
  static bool has_space();
  static bool add_item(const Item &item); // false if the bag is full
  static bool consume(ItemType type);     // use up one item of this type
  static int attack_damage();             // best weapon carried
  static void select_next(int direction);
};