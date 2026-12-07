//A* cpp file
#include "astar.hpp"
#include "level_system.hpp"
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <queue>

using ls = LevelSystem;
std::vector<sf::Vector2i> a_star::path_find(sf::Vector2i start, sf::Vector2i 
finish) 
{
  static const std::array<sf::Vector2i, 4> directions = {
      sf::Vector2i(1, 0), sf::Vector2i(0, 1), sf::Vector2i(-1, 0), sf::Vector2i(0, -1)};
  if (!ls::is_walkable(start) || !ls::is_walkable(finish)) return {};
  if (start == finish) return {};
  const int w = ls::get_width();
  const int h = ls::get_height();
  auto index = [w](const sf::Vector2i &p) { return static_cast<size_t>(p.y * w + p.x); };
  std::vector<bool> closed(static_cast<size_t>(w * h), false);
  std::vector<int> best_level(static_cast<size_t>(w * h), INT_MAX);
  std::vector<sf::Vector2i> came_from_dir(static_cast<size_t>(w * h), {0, 0});
  std::priority_queue<Node> open;
  Node n0(start, 0, 0);
  n0.update_priority(finish);
  open.push(n0);
  best_level[index(start)] = 0;
  while (!open.empty()) {
    const Node current = open.top();
    open.pop();
    const sf::Vector2i pos = current.get_pos();
    if (closed[index(pos)]) continue; 
    closed[index(pos)] = true;
    if (pos == finish) { //If goal is reached walk the direction map backwards
      std::vector<sf::Vector2i> path;
      sf::Vector2i p = pos;
      while (p != start) {
        path.push_back(p);
        p += came_from_dir[index(p)];
      }
      std::reverse(path.begin(), path.end()); //Path is inverted - reverse it
      return path;
    }

    for (const auto &dir : directions) {
      const sf::Vector2i next = pos + dir;
      if (!ls::is_walkable(next) || closed[index(next)]) continue;
      Node m0(next, current.get_level(), current.get_priority());
      m0.next_level();
      m0.update_priority(finish);
      if (m0.get_level() < best_level[index(next)]) {
        best_level[index(next)] = m0.get_level();
        came_from_dir[index(next)] = -dir; 
        open.push(m0);
      }
    }
  }
  return {}; //No path
}
Node::Node(const sf::Vector2i &pos, int level, int priority)
    : _pos(pos), _level(level), _priority(priority) {}
const sf::Vector2i &Node::get_pos() const { return _pos; }
int Node::get_level() const { return _level; }
int Node::get_priority() const { return _priority; }
unsigned int Node::estimate(const sf::Vector2i &dest) const {
  const sf::Vector2i d = dest - _pos;
  return static_cast<unsigned int>(std::abs(d.x) + std::abs(d.y));
}
void Node::update_priority(const sf::Vector2i &dest) {
  _priority = _level + static_cast<int>(estimate(dest)) * 10; //Formula from lab 8
}
void Node::next_level() { _level += 10; }

//std::priority_queue is a max-heap, so less means a higher priority value
bool Node::operator<(const Node &other) const { return _priority > other._priority; }