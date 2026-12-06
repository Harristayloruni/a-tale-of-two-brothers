//AI Components hpp file, based on labs 8 and 9
#pragma once
#include "decision_tree.hpp"
#include "ecm.hpp"
#include <SFML/System/Vector2.hpp>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

//Steering section//
struct SteeringOutput {
sf::Vector2f direction; //Direction of travel (unit vector, or scaled for arrive)
float rotation;         
//Rotation of travel
};
using SteeringFunction = std::function<SteeringOutput(const sf::Vector2f &, const sf::Vector2f &)>;

struct SteeringBehaviours {
static SteeringFunction seek;
static SteeringFunction flee;
static SteeringFunction stationary;
static SteeringFunction arrive; //Added action to slow down near target
  static constexpr float arrive_radius = 48.f;
};

//Moves entity through its PhysicsComponent if it has one,if not, it sets its position directly 
void ai_move(Entity *e, const sf::Vector2f &velocity, float dt);

//Seek the target when far away, flee when too close.
class SteeringComponent : public Component {
public:
  SteeringComponent() = delete;
  SteeringComponent(Entity *p, Entity *target, float max_speed, float 
seek_range = 100.f,
                    float flee_range = 50.f);
  void update(const float &dt) override;
  void render() override {}
  void set_target(Entity *target);
protected:
  Entity *_target;
  float _max_speed;
  float _seek_range;
  float _flee_range;
};

//Follows a path of grid tiles produced by a* path_find
class PathfindingComponent : public Component {
public:
  PathfindingComponent() = delete;
  PathfindingComponent(Entity *p, float speed);
  void update(const float &dt) override;
  void render() override {}
  void set_path(const std::vector<sf::Vector2i> &path);
  bool go_to(const sf::Vector2i &tile); // runs A* from the current tile
  bool has_path() const;
  void clear();
  void set_speed(float speed);
  protected:
  std::vector<sf::Vector2i> _path;
  size_t _index = 0;
  float _speed;
  };

//State machine section//
class State {
public:
virtual ~State() = default;
virtual void execute(Entity *owner, const float &dt) = 0;
virtual void on_enter(Entity *) {} //Added runs once when the state starts
virtual void on_exit(Entity *) {}  
};

class StateMachineComponent : public Component {
private:
std::unordered_map<std::string, std::shared_ptr<State>> _states;
std::shared_ptr<State> _current_state;
std::string _current_state_name;

public:
StateMachineComponent() = delete;
explicit StateMachineComponent(Entity *p);
void update(const float &dt) override;
void render() override {}
void add_state(const std::string &name, std::shared_ptr<State> state);
std::shared_ptr<State> get_state(const std::string &name) const;
void remove_state(const std::string &name);
void change_state(const std::string &name);
const std::string &current_state() const { return _current_state_name; }
};

//Decision tree//
class DecisionTreeComponent : public Component {
private:
std::shared_ptr<DecisionTreeNode> _decision_tree;
bool _every_frame;
public:
DecisionTreeComponent() = delete;
DecisionTreeComponent(Entity *p, std::shared_ptr<DecisionTreeNode> 
decision_tree,
                        bool every_frame = true);
  void update(const float &dt) override; //Makes a decision every frame 

 void render() override {}
  void decide();    //Turn based
};  