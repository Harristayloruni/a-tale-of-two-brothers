// engine_tests.cpp - small self-checking tests for the engine (no window needed)
#include "ai_cmps.hpp"
#include "astar.hpp"
#include "decision_tree.hpp"
#include "ecm.hpp"
#include "level_system.hpp"
#include <SFML/System/Vector2.hpp>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

using ls = LevelSystem;

static int failures = 0;

// NOTE: every backslash below must be the LAST character on its line
// (no trailing spaces), otherwise the macro ends early.
#define CHECK(cond)                                                          \
  do {                                                                       \
    if (!(cond)) {                                                           \
      std::cerr << "FAIL line " << __LINE__ << ": " #cond << std::endl;      \
      ++failures;                                                            \
    }                                                                        \
  } while (0)

class CounterComponent : public Component {
public:
  explicit CounterComponent(Entity *p) : Component(p) {}
  void update(const float &) override { ++count; }
  void render() override {}
  int count = 0;
};

class DerivedCounter : public CounterComponent {
public:
  explicit DerivedCounter(Entity *p) : CounterComponent(p) {}
};

class FlagState : public State {
public:
  explicit FlagState(int &target, int value) : _t(target), _v(value) {}
  void execute(Entity *, const float &) override { _t = _v; }

private:
  int &_t;
  int _v;
};

int main() {
  // LevelSystem: parsing with Windows line endings and no final newline
  {
    std::ofstream f("test_level.txt", std::ios::binary);
    f << "wwwww\r\nws  w\r\nw w e\r\nwwwww"; // CRLF + missing final newline
  }
  ls::load_level("test_level.txt", 10.f);
  CHECK(ls::get_width() == 5);
  CHECK(ls::get_height() == 4);
  CHECK(ls::get_tile({1, 1}) == ls::START);
  CHECK(ls::get_tile({4, 2}) == ls::END);
  CHECK(ls::get_tile_at({15.f, 15.f}) == ls::START);
  CHECK(ls::get_tile_at({-5.f, 0.f}) == ls::WALL);
  CHECK(ls::find_tiles(ls::WALL).size() == 14);

  // every wall tile covered once
  {
    auto groups = ls::get_groups(ls::WALL);
    int covered = 0;
    for (auto &g : groups)
      covered += static_cast<int>(g.size.x * g.size.y);
    CHECK(covered == 14);
    CHECK(groups.size() < 14);
  }

  // A* path from start to a nearby tile
  {
    auto path = a_star::path_find({1, 1}, {3, 2});
    CHECK(!path.empty());
    if (!path.empty()) {
      CHECK(path.back() == sf::Vector2i(3, 2));
    }
    CHECK(path.size() == 3); // (2,1) (3,1) (3,2)
    for (auto &p : path)
      CHECK(ls::is_walkable(p));

    CHECK(a_star::path_find({1, 1}, {0, 0}).empty()); // wall target -> no path
  }

  // ECM add / get / compatible components, deletion
  {
    EntityManager em;
    auto e = std::make_shared<Entity>();
    em.list.push_back(e);
    e->add_tag("enemy");
    auto c = e->add_component<DerivedCounter>();
    em.update(0.016f);
    CHECK(c->count == 1);
    CHECK(e->get_components<CounterComponent>().empty()); // exact type only
    CHECK(e->get_compatible_components<CounterComponent>().size() == 1);
    CHECK(em.find("enemy").size() == 1);
    e->set_for_delete();
    em.update(0.016f);
    CHECK(em.list.empty());
  }

  // State machine
  {
    Entity e;
    int value = 0;
    auto sm = e.add_component<StateMachineComponent>();
    sm->add_state("a", std::make_shared<FlagState>(value, 1));
    sm->add_state("b", std::make_shared<FlagState>(value, 2));
    sm->change_state("a");
    e.update(0.f);
    CHECK(value == 1);
    sm->change_state("b");
    e.update(0.f);
    CHECK(value == 2 && sm->current_state() == "b");
    sm->change_state("missing"); // unknown state is ignored
    CHECK(sm->current_state() == "b");
  }

  // Decision trees
  {
    int chosen = 0;
    auto yes = std::make_shared<ActionNode>([&](Entity *) { chosen = 1; });
    auto no = std::make_shared<ActionNode>([&](Entity *) { chosen = 2; });
    bool flag = true;
    ConditionDecision tree([&](Entity *) { return flag; }, yes, no);
    tree.make_decision(nullptr);
    CHECK(chosen == 1);
    flag = false;
    tree.make_decision(nullptr);
    CHECK(chosen == 2);

    // RandomMultiDecision never goes out of range
    RandomMultiDecision r({yes, no});
    for (int i = 0; i < 200; ++i)
      r.make_decision(nullptr);
  }

  // Steering
  {
    auto out = SteeringBehaviours::seek({10.f, 0.f}, {0.f, 0.f});
    CHECK(out.direction.x > 0.99f && out.direction.y == 0.f);
    out = SteeringBehaviours::flee({10.f, 0.f}, {0.f, 0.f});
    CHECK(out.direction.x < -0.99f);
    out = SteeringBehaviours::arrive({10.f, 0.f}, {0.f, 0.f});
    CHECK(out.direction.x > 0.f && out.direction.x < 1.f); // slowing inside radius
  }

  std::remove("test_level.txt");
  if (failures == 0)
    std::cout << "All engine tests passed" << std::endl;
  return failures == 0 ? 0 : 1;
}