// Chapter 7 checkpoint: a rat that waits, spots the wizard and chases him
// around walls with A* - driven by a state machine (Labs 8 and 9).
#include "ai_cmps.hpp"
#include "audio.hpp"
#include "engine.hpp"
#include "graphics_cmps.hpp"
#include "input.hpp"
#include "level_system.hpp"
#include "math.hpp"
#include "physics.hpp"
#include "physics_cmps.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "settings.hpp"

using ls = LevelSystem;

sf::IntRect tile(int index) { return {(index % 12) * 16, (index / 12) * 16, 
16, 16}; }

class QuitComponent : public Component {
public:
    explicit QuitComponent(Entity *p) : Component(p) {}
    void update(const float &) override {
        if (Input::was_pressed(Action::Menu)) GameSystem::quit();
    }
    void render() override {}
};

// Two states for the rat (Lab 9). Each state decides when to switch.
class IdleState : public State {
public:
  explicit IdleState(Entity *player) : _player(player) {}
  void on_enter(Entity *owner) override {
    owner->get_component<PathfindingComponent>()->clear();
    ai_move(owner, {0.f, 0.f}, 0.f);
  }
  void execute(Entity *owner, const float &) override {
    if (math::distance(owner -> get_position(), _player -> get_position()) < 400.f) {
      owner->get_component<StateMachineComponent>()->change_state("chase");
    }
  }
private:
  Entity *_player;
};
class ChaseState : public State {
public:
  explicit ChaseState(Entity *player) : _player(player) {}
  void execute(Entity *owner, const float &dt) override {
    if (math::distance(owner->get_position(), _player->get_position()) > 700.f) {
      owner->get_component<StateMachineComponent>()->change_state("idle");
      return;
    }
    _timer -= dt;
    if (_timer <= 0.f) { // re-plan the A* path a few times per second
      _timer = 0.4f;
      owner->get_component<PathfindingComponent>()-> go_to (ls::world_to_grid(_player -> get_position()));
    }
  }
private:
  Entity *_player;
  float _timer = 0.f;
};
class TestScene : public Scene {
public:
  TestScene() { _uses_physics = true; }
   void load() override {
    ls::set_offset({0.f, 120.f});
    ls::set_texture(Resources::get<sf::Texture>
("img/tilemap_packed.png").get());
    for (auto t : {ls::EMPTY, ls::START, ls::ENEMY, ls::BOSS, ls::CHEST, ls::NPC, ls::WAYPOINT}) {
      ls::set_tile_rects(t, {tile(48), tile(48), tile(48), tile(49)});
    }
    ls::set_tile_rects(ls::WALL, {tile(40)});
    ls::set_tile_rects(ls::END, {tile(33)});
    ls::load_level("resources/levels/level1_room1.txt", 64.f);
    for (const auto &rect : ls::get_groups(ls::WALL)) {
      const sf::Vector2f size(rect.size.x * 64.f, rect.size.y * 64.f);
      auto wall = make_entity();
      wall->set_position(ls::get_tile_position(rect.top_left) + size * 0.5f);
      wall->add_component<StaticColliderComponent>(size);
    }
    auto wizard = make_entity();
    wizard->set_position(ls::get_start_position());
    wizard->add_component<SpriteComponent>("img/tilemap_packed.png", tile(84)) -> set_scale(4.f);
    wizard->add_component<PlayerPhysicsComponent>(22.f, 320.f);
    wizard->add_component<QuitComponent>();
    auto rat = make_entity();
    rat->set_position(ls::get_tile_center({20, 2}));
    rat->add_component<SpriteComponent>("img/tilemap_packed.png", tile(123)) -> set_scale(4.f);
    rat->add_component<PhysicsComponent>(true)->create_circle_shape(22.f, 1.f, 0.f, 0.f);
    rat->add_component<PathfindingComponent>(150.f);
    auto sm = rat->add_component<StateMachineComponent>();
    sm->add_state("idle", std::make_shared<IdleState>(wizard.get()));
    sm->add_state("chase", std::make_shared<ChaseState>(wizard.get()));
    sm->change_state("idle");
  }
  void render() override {
    ls::render(Renderer::get_window());
    Scene::render();
  }
};
int main() {
Settings::load();
Input::initialise();
Audio::initialise();
Physics::initialise();
GameSystem::set_debug_font("fonts/RobotoMono-Regular.ttf");
auto scene = std::make_shared<TestScene>();
GameSystem::set_active_scene(scene);
GameSystem::start(1920, 1080, "A Tale of Two Brothers", true);
scene->unload();
Physics::shutdown();
Settings::save();
Audio::shutdown();
Resources::clear();
return 0;
}