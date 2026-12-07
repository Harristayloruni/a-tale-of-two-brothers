//game data hpp file, game content and the player's run state
#pragma once
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>

//Items section
enum class ItemType { Weapon, RedPotion, BluePotion, GreenPotion };

struct Item {
  ItemType type;
  std::string name;
  int power;        //Weapon damage (potions use Parameters values)
  sf::Color colour; 
  int sprite;       
};

sf::IntRect tile_rect(int index);

//Sprite indices for things that are not items/enemies
namespace sprites {
constexpr int wizard = 84, knight = 96, chest_closed = 89, chest_open = 91;
constexpr int floor_a = 48, floor_b = 49, floor_c = 42, wall = 40, wall_b = 57;
constexpr int door_locked = 45, door_open = 33, boss_floor = 30;
} 

namespace items {
Item wooden_staff();
Item ember_staff();
Item knight_sword();
Item red_potion();
Item blue_potion();
Item green_potion();
} 

//Enemies section 
enum class EnemyKind { Rat, Bat, Ghost, Cyclops, EvilWizard };

struct EnemyDef {
  EnemyKind kind;
  std::string name;
  int max_health;
  int damage;
  float speed;        //Dungeon movement speed (px/s)
  float detect_range; //Starts chasing the player inside this distance
  float radius;
  sf::Color colour;
  bool is_boss;
  int heals;          //Bosses can heal in battle (decision tree)
  int sprite;         
};

const EnemyDef &enemy_def(EnemyKind kind);

//Rooms/levels section
struct RoomDef {
  std::string file; //in resources/levels/
  std::string name;
  std::vector<EnemyKind> enemy_pool;  //What an 'n' tile spawns
  std::optional<EnemyKind> boss;      //What a 'b' tile spawns
  std::vector<Item> chest_loot;       //One item per 'c' tile, in order
  std::vector<std::string> npc_lines; //The wounded knight's dialogue
};

struct LevelDef {
  std::string name;
  std::vector<RoomDef> rooms;
};

const std::vector<LevelDef> &levels();

//Player state for a run section
struct PlayerData {
  PlayerData() = delete;
  static int health;
  static int max_health;
  static std::array<std::optional<Item>, 6> bag;
  static int selected; //Hot bar slot
  static int level;
  static int room;
  static bool intro_seen;

  static void reset();
  static int count(ItemType type);
  static bool has_space();
  static bool add_item(const Item &item); //False if the bag is full
  static bool consume(ItemType type);     //Use up one item of this type    EXTRA NOTE: these couple of lines would have been great if I had more time to expand the game play
  static int attack_damage();             //Best weapon carried
  static void select_next(int direction);
};