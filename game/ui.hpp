// ui.hpp
// Small reusable UI pieces for our scenes (GDD "User Interface Assets":
// health bar, inventory, dialogue window, menu, instruction windows).
// Everything is queued through the engine Renderer on the UI/OVERLAY layers.
// Not from a specific lab - built on Lab 2 text drawing and Lab 5 Renderer.
#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>
// Centre a text's origin (used everywhere for titles/menus).
void centre_origin(sf::Text &text);
// A vertical list of options navigated with Up/Down + Interact, or the mouse.
class MenuList {
public:
  void set_items(const std::vector<std::string> &items, const sf::Vector2f 
&centre,
                 unsigned int char_size = 44, float spacing = 64.f, float 
box_width = 900.f);
  void set_item_text(size_t index, const std::string &text);
  int update();          // returns the index chosen this frame, or -1
  void render(int layer);
  int get_selected() const;
  void set_selected(int index);
  size_t size() const;
private:
  std::vector<sf::Text> _texts;
  std::vector<sf::RectangleShape> _boxes;
  int _selected = 0;
  std::shared_ptr<sf::Font> _font;
  void _refresh_colours();
};
// Dialogue window: shows one line at a time, Interact advances.
class DialogueBox {
public:
  void init();
  void show(const std::vector<std::string> &lines);
  void update();
  void render();
  bool is_open() const;
private:
  sf::RectangleShape _box;
  sf::Text _text;
  sf::Text _hint;
  std::vector<std::string> _lines;
  size_t _index = 0;
  bool _open = false;
float _ignore_frames = 0;
};
// The always-visible HUD (GDD: "The player's health and potion count should
// always be shown on the Screen") + the 6-slot hot bar.
class Hud {
public:
void init();
void update(const std::string &room_name, float dt);
void render();
void show_message(const std::string &msg, float seconds = 2.5f);
private:
sf::RectangleShape _band;
sf::RectangleShape _hp_back, _hp_fill;
sf::Text _hp_text, _room_text, _item_text, _message;
std::vector<sf::Sprite> _potion_icons;
std::vector<sf::Text> _potion_counts;
std::vector<sf::RectangleShape> _slots;
std::vector<sf::Sprite> _slot_icons;
std::vector<bool> _slot_used;
float _message_timer = 0.f;
};