// ai_cmps.cpp - see ai_cmps.hpp (Labs 8 and 9)
#include "ai_cmps.hpp"
#include "astar.hpp"
#include "level_system.hpp"
#include "math.hpp"
#include "physics_cmps.hpp"

using ls = LevelSystem;

// ------------------------------------------------------------- Steering ---

// Lab 9 version (lambdas stored in std::function).
SteeringFunction SteeringBehaviours::seek =
    [](const sf::Vector2f &target, const sf::Vector2f &self) -> SteeringOutput {
  return {math::normalize(target - self), 0.f};
};

SteeringFunction SteeringBehaviours::flee =
    [](const sf::Vector2f &target, const sf::Vector2f &self) -> SteeringOutput {
  return {math::normalize(self - target), 0.f};
};

SteeringFunction SteeringBehaviours::stationary =
    [](const sf::Vector2f &, const sf::Vector2f &) -> SteeringOutput {
  return {{0.f, 0.f}, 0.f};
};

SteeringFunction SteeringBehaviours::arrive =
    [](const sf::Vector2f &target, const sf::Vector2f &self) -> SteeringOutput {
  const sf::Vector2f to_target = target - self;
  const float dist = math::length(to_target);
  if (dist < 2.f) return {{0.f, 0.f}, 0.f};
  // Full speed outside the radius, slowing linearly inside it.
  const float scale = dist < SteeringBehaviours::arrive_radius
                          ? dist / SteeringBehaviours::arrive_radius
                          : 1.f;
  return {(to_target / dist) * scale, 0.f};
};

void ai_move(Entity *e, const sf::Vector2f &velocity, float dt) {
  if (auto phys = e->get_component<PhysicsComponent>()) {
    phys->set_velocity(velocity); // physics handles walls & collisions
    return;
  }
  // No physics: "valid_move" check against walls.
  const sf::Vector2f new_pos = e->get_position() + velocity * dt;
  if (!ls::is_loaded() || ls::get_tile_at(new_pos) != ls::WALL) {
    e->set_position(new_pos);
  }
}

SteeringComponent::SteeringComponent(Entity *p, Entity *target, float max_speed,
                                     float seek_range, float flee_range)
    : Component(p), _target(target), _max_speed(max_speed),
      _seek_range(seek_range), _flee_range(flee_range) {}

void SteeringComponent::update(const float &dt) {
  if (_target == nullptr) return;
  const float dist =
      math::distance(_parent->get_position(), _target->get_position());
  SteeringOutput output = SteeringBehaviours::stationary({}, {});
  if (dist > _seek_range) { // far away -> seek
    output = SteeringBehaviours::seek(_target->get_position(),
                                      _parent->get_position());
  } else if (dist < _flee_range) { // too close -> flee
    output = SteeringBehaviours::flee(_target->get_position(),
                                      _parent->get_position());
  }
  ai_move(_parent, output.direction * _max_speed, dt);
}

void SteeringComponent::set_target(Entity *target) { _target = target; }

// ------------------------------------------------------------ Pathfinding ---

PathfindingComponent::PathfindingComponent(Entity *p, float speed)
    : Component(p), _speed(speed) {}

void PathfindingComponent::update(const float &dt) {
  if (_index >= _path.size()) {
    if (!_path.empty()) { // just finished: stop
      ai_move(_parent, {0.f, 0.f}, dt);
      _path.clear();
      _index = 0;
    }
    return;
  }

  // Steer smoothly: seek each tile centre, arrive at the final one.
  const sf::Vector2f target = ls::get_tile_center(_path[_index]);
  const bool last = (_index + 1 == _path.size());
  const SteeringOutput out =
      last ? SteeringBehaviours::arrive(target, _parent->get_position())
           : SteeringBehaviours::seek(target, _parent->get_position());
  ai_move(_parent, out.direction * _speed, dt);

  if (math::distance(_parent->get_position(), target) <
      ls::get_tile_size() * (last ? 0.08f : 0.3f)) {
    ++_index;
  }
}

void PathfindingComponent::set_path(const std::vector<sf::Vector2i> &path) {
  _index = 0;
  _path = path;
}

bool PathfindingComponent::go_to(const sf::Vector2i &tile) {
  const sf::Vector2i from = ls::world_to_grid(_parent->get_position());
  set_path(a_star::path_find(from, tile));
  return !_path.empty();
}

bool PathfindingComponent::has_path() const { return _index < _path.size(); }

void PathfindingComponent::clear() {
  _path.clear();
  _index = 0;
}

void PathfindingComponent::set_speed(float speed) { _speed = speed; }

// --------------------------------------------------------- State machine ---

StateMachineComponent::StateMachineComponent(Entity *p)
    : Component(p), _current_state(nullptr) {}

void StateMachineComponent::update(const float &dt) {
  if (_current_state != nullptr) {
    _current_state->execute(_parent, dt);
  }
}

void StateMachineComponent::add_state(const std::string &name,
                                      std::shared_ptr<State> state) {
  _states[name] = std::move(state);
}

std::shared_ptr<State>
StateMachineComponent::get_state(const std::string &name) const {
  auto found = _states.find(name);
  return found != _states.end() ? found->second : nullptr;
}

void StateMachineComponent::remove_state(const std::string &name) {
  _states.erase(name);
}

void StateMachineComponent::change_state(const std::string &name) {
  auto found = _states.find(name);
  if (found == _states.end()) return;
  if (_current_state) _current_state->on_exit(_parent);
  _current_state = found->second;
  _current_state_name = name;
  _current_state->on_enter(_parent);
}

// --------------------------------------------------------- Decision tree ---

DecisionTreeComponent::DecisionTreeComponent(
    Entity *p, std::shared_ptr<DecisionTreeNode> decision_tree,
    bool every_frame)
    : Component(p), _decision_tree(std::move(decision_tree)),
      _every_frame(every_frame) {}

void DecisionTreeComponent::update(const float &) {
  if (_every_frame) decide();
}

void DecisionTreeComponent::decide() {
  if (_decision_tree) _decision_tree->make_decision(_parent);
}