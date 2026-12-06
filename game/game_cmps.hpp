// game_cmps.hpp
// Game-specific components (ECM pattern from Lab 5 "PacMan 2"; the lab says
// "keep components in the game code" until they are proven to be generic).
#pragma once
#include "ai_cmps.hpp"
#include "ecm.hpp"
#include "game_data.hpp"
#include <string>
#include <vector>
// Enemy stats used by the battle scene.
class CombatStatsComponent : public Component {
public:
CombatStatsComponent(Entity *p, const EnemyDef &def);
void update(const float &) override {}
void render() override {}
const EnemyDef &get_def() const;
private:
EnemyDef _def;
};
// Things the player can press Interact on: chests, the knight, exits.
// (GDD "Procedures": interact with exits, loot chests, challenge enemies.)
class InteractableComponent : public Component {
public:
enum class Kind { Chest, Npc };
InteractableComponent(Entity *p, Kind kind);
void update(const float &) override {}
void render() override {}
Kind get_kind() const;
std::vector<Item> contents;           
std::vector<std::string> lines;       
private:
Kind _kind;
};
// chest
// npc dialogue
// ------------------------------------------------------------ Enemy AI ----
// Lab 9 "State Machines": each enemy has a StateMachineComponent with these
// states. Like Lab 9's NormalState/NearState, the states check the distance to
// the player and change state themselves. Movement uses Lab 8 A* pathfinding
// (PathfindingComponent) and steering, through physics, so enemies walk
// around walls.
// Wander near home: pick a random reachable tile, walk there, wait, repeat.
class WanderState : public State {
public:
WanderState(Entity *player, sf::Vector2i home, float detect_range);
void execute(Entity *owner, const float &dt) override;
void on_enter(Entity *owner) override;
private:
Entity *_player;
sf::Vector2i _home;
float _detect_range;
float _wait = 0.f;
};
// Chase the player, re-planning the A* path a few times per second.
class ChaseState : public State {
public:
ChaseState(Entity *player, float detect_range);
void execute(Entity *owner, const float &dt) override;
void on_enter(Entity *owner) override;
private:
Entity *_player;
float _detect_range;
float _repath_timer = 0.f;
};
// Bosses stand guard until the player comes close (then they chase).
class GuardState : public State {
public:
GuardState(Entity *player, float detect_range);
void execute(Entity *owner, const float &dt) override;
void on_enter(Entity *owner) override;
private:
Entity *_player;
float _detect_range;
};