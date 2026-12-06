// game_cmps.cpp - see game_cmps.hpp
#include "game_cmps.hpp"
#include "level_system.hpp"
#include "math.hpp"
#include "physics_cmps.hpp"
#include <random>
using ls = LevelSystem;
namespace {
std::default_random_engine &rng() {
static std::random_device rd;
static std::default_random_engine e(rd());
return e;
}
float distance_to(Entity *a, Entity *b) { return math::distance(a->get_position(), b->get_position()); }
void stop(Entity *owner) {
if (auto pf = owner->get_component<PathfindingComponent>()) pf->clear();
ai_move(owner, {0.f, 0.f}, 0.f);
}
} // namespace
// ----------------------------------------------------- CombatStatsComponent ----
CombatStatsComponent::CombatStatsComponent(Entity *p, const EnemyDef &def) : 
Component(p), _def(def) {}
const EnemyDef &CombatStatsComponent::get_def() const { return _def; }
// ---------------------------------------------------- InteractableComponent ----
InteractableComponent::InteractableComponent(Entity *p, Kind kind) : 
Component(p), _kind(kind) {}
InteractableComponent::Kind InteractableComponent::get_kind() const { return _kind; }
// -------------------------------------------------------------- WanderState ----
WanderState::WanderState(Entity *player, sf::Vector2i home, float 
detect_range)
    : _player(player), _home(home), _detect_range(detect_range) {}
void WanderState::on_enter(Entity *owner) {
  stop(owner);
  _wait = 0.5f;
}
void WanderState::execute(Entity *owner, const float &dt) {
  if (distance_to(owner, _player) < _detect_range) {
    owner->get_component<StateMachineComponent>()->change_state("chase");
    return;
  }
  auto pf = owner->get_component<PathfindingComponent>();
  if (pf->has_path()) return;
  _wait -= dt;
  if (_wait > 0.f) {
    ai_move(owner, {0.f, 0.f}, dt);
    return;
  }
  // Pick a random walkable tile within 4 tiles of home.
  std::uniform_int_distribution<int> d(-4, 4);
  for (int tries = 0; tries < 8; ++tries) {
    const sf::Vector2i t = _home + sf::Vector2i(d(rng()), d(rng()));
    if (ls::is_walkable(t) && pf->go_to(t)) break;
  }
  std::uniform_real_distribution<float> w(0.8f, 2.2f);
  _wait = w(rng());
}
// --------------------------------------------------------------- ChaseState ----
ChaseState::ChaseState(Entity *player, float detect_range)
    : _player(player), _detect_range(detect_range) {}
void ChaseState::on_enter(Entity *) { _repath_timer = 0.f; }
void ChaseState::execute(Entity *owner, const float &dt) {
     // Give up if the player gets well away (hysteresis avoids flickering).
  if (distance_to(owner, _player) > _detect_range * 1.6f) {
    owner->get_component<StateMachineComponent>()->change_state("idle");
    return;
  }
  auto pf = owner->get_component<PathfindingComponent>();
  // When very close, steer straight at the player (Lab 8 seek) ...
  if (distance_to(owner, _player) < ls::get_tile_size() * 1.2f) {
    pf->clear();
    const auto speed = owner->get_component<CombatStatsComponent>()->get_def().speed;
    const SteeringOutput out = SteeringBehaviours::seek(_player->get_position(), owner->get_position());
    ai_move(owner, out.direction * speed, dt);
    return;
  }
  // ... otherwise follow an A* path around the walls (Lab 8 pathfinding).
  _repath_timer -= dt;
  if (_repath_timer <= 0.f || !pf->has_path()) {
    _repath_timer = 0.4f; // A* a few times per second, not every frame (optimisation)
    pf->go_to(ls::world_to_grid(_player->get_position()));
  }
}
// --------------------------------------------------------------- GuardState ----
GuardState::GuardState(Entity *player, float detect_range)
    : _player(player), _detect_range(detect_range) {}
void GuardState::on_enter(Entity *owner) { stop(owner); }
void GuardState::execute(Entity *owner, const float &dt) {
  ai_move(owner, {0.f, 0.f}, dt);
  if (distance_to(owner, _player) < _detect_range) {
    owner->get_component<StateMachineComponent>()->change_state("chase");
  }
}