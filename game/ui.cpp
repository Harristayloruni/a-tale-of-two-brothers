// ui.cpp - see ui.hpp
#include "ui.hpp"
#include "audio.hpp"
#include "engine.hpp"
#include "game_data.hpp"
#include "game_parameters.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include <algorithm>
using param = Parameters;
void centre_origin(sf::Text &text) {
const sf::FloatRect b = text.getLocalBounds();
text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
}
// --------------------------------------------------------------- MenuList ----
void MenuList::set_items(const std::vector<std::string> &items, const 
sf::Vector2f &centre,
                         unsigned int char_size, float spacing, float 
box_width) {
  _font = Resources::get<sf::Font>(param::font);
  _texts.clear();
  _boxes.clear();
  const float top = centre.y - spacing * (static_cast<float>(items.size()) - 
1.f) / 2.f;
  for (size_t i = 0; i < items.size(); ++i) {
    sf::Text t(items[i], *_font, char_size);
    centre_origin(t);
    t.setPosition(centre.x, top + spacing * static_cast<float>(i));
    _texts.push_back(t);
    sf::RectangleShape box({box_width, spacing * 0.86f});
    box.setOrigin(box_width / 2.f, spacing * 0.43f);
    box.setPosition(t.getPosition());
    _boxes.push_back(box);
  }
  _selected = std::min(_selected, static_cast<int>(items.size()) - 1);
  if (_selected < 0) _selected = 0;
  _refresh_colours();
}
void MenuList::set_item_text(size_t index, const std::string &text) {
  if (index >= _texts.size()) return;
  _texts[index].setString(text);
  const sf::Vector2f pos = _texts[index].getPosition();
  centre_origin(_texts[index]);
  _texts[index].setPosition(pos);
}
int MenuList::update() {
  if (_texts.empty()) return -1;
  const int n = static_cast<int>(_texts.size());
  int chosen = -1;
  if (Input::was_pressed(Action::Up)) {
    _selected = (_selected - 1 + n) % n;
    Audio::play_sound(param::sfx_select);
     }
  if (Input::was_pressed(Action::Down)) {
    _selected = (_selected + 1) % n;
    Audio::play_sound(param::sfx_select);
  }
  // Mouse: hover selects, click chooses (keyboard & mouse support).
  const sf::Vector2f mouse = GameSystem::get_mouse_position();
  static sf::Vector2f last_mouse = mouse;
  const bool mouse_moved = mouse != last_mouse;
  last_mouse = mouse;
  for (int i = 0; i < n; ++i) {
    if (_boxes[static_cast<size_t>(i)].getGlobalBounds().contains(mouse)) {
      if (mouse_moved && _selected != i) _selected = i;
      if (Input::mouse_clicked()) chosen = i;
    }
  }
  if (Input::was_pressed(Action::Interact)) chosen = _selected;
  if (chosen >= 0) Audio::play_sound(param::sfx_select, 1.3f);
  _refresh_colours();
  return chosen;
}
void MenuList::render(int layer) {
  Renderer::queue(&_boxes[static_cast<size_t>(_selected)], layer);
  for (const auto &t : _texts) Renderer::queue(&t, layer);
}
int MenuList::get_selected() const { return _selected; }
void MenuList::set_selected(int index) { _selected = std::clamp(index, 0, 
std::max(0, static_cast<int>(_texts.size()) - 1)); _refresh_colours(); }
size_t MenuList::size() const { return _texts.size(); }
void MenuList::_refresh_colours() {
  for (size_t i = 0; i < _texts.size(); ++i) {
    const bool sel = static_cast<int>(i) == _selected;
    _texts[i].setFillColor(sel ? sf::Color(255, 220, 120) : sf::Color(200, 
200, 210));
    _boxes[i].setFillColor(sf::Color(255, 255, 255, sel ? 28 : 0));
    _boxes[i].setOutlineThickness(sel ? 2.f : 0.f);
    _boxes[i].setOutlineColor(sf::Color(255, 220, 120, 120));
  }
}
// ------------------------------------------------------------ DialogueBox ----
void DialogueBox::init() {
  auto font = Resources::get<sf::Font>(param::font);
  _box.setSize({1500.f, 190.f});
  _box.setPosition((param::game_width - 1500.f) / 2.f, param::game_height - 
230.f);
  _box.setFillColor(sf::Color(15, 12, 25, 235));
  _box.setOutlineThickness(3.f);
  _box.setOutlineColor(sf::Color(200, 170, 90));
  _text.setFont(*font);
  _text.setCharacterSize(32);
  _text.setFillColor(sf::Color::White);
  _text.setPosition(_box.getPosition() + sf::Vector2f(36.f, 30.f));
  _hint.setFont(*font);
  _hint.setCharacterSize(22);
  _hint.setFillColor(sf::Color(200, 170, 90));
}
void DialogueBox::show(const std::vector<std::string> &lines) {
  if (lines.empty()) return;
  _lines = lines;
  _index = 0;
  _open = true;
  _ignore_frames = 1; // don't let the key that opened it also skip line 1
  _text.setString(_lines[0]);
}
void DialogueBox::update() {
  if (!_open) return;
  if (_ignore_frames > 0) {
    --_ignore_frames;
    return;
  }
  if (Input::was_pressed(Action::Interact) || Input::mouse_clicked()) {
    ++_index;
    if (_index >= _lines.size()) {
      _open = false;
      return;
    }
    _text.setString(_lines[_index]);
    Audio::play_sound(param::sfx_select);
  }
   _hint.setString("[" + Input::key_name(Input::get_key(Action::Interact)) + 
"] continue  (" +
                  std::to_string(_index + 1) + "/" + 
std::to_string(_lines.size()) + ")");
  const sf::FloatRect b = _hint.getLocalBounds();
  _hint.setPosition(_box.getPosition().x + _box.getSize().x - b.width - 30.f,
                    _box.getPosition().y + _box.getSize().y - 42.f);
}
void DialogueBox::render() {
  if (!_open) return;
  Renderer::queue(&_box, Renderer::OVERLAY);
  Renderer::queue(&_text, Renderer::OVERLAY);
  Renderer::queue(&_hint, Renderer::OVERLAY);
}
bool DialogueBox::is_open() const { return _open; }
// -------------------------------------------------------------------- Hud ----
void Hud::init() {
  auto font = Resources::get<sf::Font>(param::font);
  _band.setSize({static_cast<float>(param::game_width), param::hud_height});
  _band.setFillColor(sf::Color(20, 16, 30));
  _hp_back.setSize({420.f, 30.f});
  _hp_back.setPosition(40.f, 24.f);
  _hp_back.setFillColor(sf::Color(60, 20, 25));
  _hp_back.setOutlineThickness(2.f);
  _hp_back.setOutlineColor(sf::Color(180, 160, 150));
  _hp_fill.setPosition(_hp_back.getPosition());
  _hp_fill.setFillColor(sf::Color(210, 50, 60));
  _hp_text.setFont(*font);
  _hp_text.setCharacterSize(22);
  _hp_text.setPosition(50.f, 25.f);
  // Potion counters: red / blue / green (sprites from the tileset)
  auto tex = Resources::get<sf::Texture>(param::tileset);
  const int icons[] = {items::red_potion().sprite, 
items::blue_potion().sprite,
                       items::green_potion().sprite};
  _potion_icons.clear();
  _potion_counts.clear();
   for (int i = 0; i < 3; ++i) {
    sf::Sprite c(*tex, tile_rect(icons[i]));
    c.setOrigin(8.f, 8.f);
    c.setScale(2.5f, 2.5f);
    c.setPosition(56.f + i * 110.f, 86.f);
    _potion_icons.push_back(c);
    sf::Text t("x0", *font, 24);
    t.setPosition(76.f + i * 110.f, 70.f);
    _potion_counts.push_back(t);
  }
  _room_text.setFont(*font);
  _room_text.setCharacterSize(30);
  _room_text.setFillColor(sf::Color(230, 210, 160));
  _item_text.setFont(*font);
  _item_text.setCharacterSize(22);
  _item_text.setFillColor(sf::Color(200, 200, 210));
  _message.setFont(*font);
  _message.setCharacterSize(30);
  _message.setFillColor(sf::Color(255, 230, 150));
  _message.setOutlineThickness(2.f);
  _message.setOutlineColor(sf::Color::Black);
  _slots.clear();
  _slot_icons.clear();
  const float slot = 64.f, gap = 12.f;
  const float start_x = param::game_width - 40.f - param::inventory_slots * 
(slot + gap) + gap;
  for (int i = 0; i < param::inventory_slots; ++i) {
    sf::RectangleShape r({slot, slot});
    r.setPosition(start_x + i * (slot + gap), 14.f);
    r.setFillColor(sf::Color(40, 34, 55));
    _slots.push_back(r);
    sf::Sprite icon(*tex);
    icon.setOrigin(8.f, 8.f);
    icon.setScale(3.5f, 3.5f);
    icon.setPosition(r.getPosition() + sf::Vector2f(slot / 2.f, slot / 2.f));
    _slot_icons.push_back(icon);
    _slot_used.push_back(false);
  }
}
void Hud::update(const std::string &room_name, float dt) {
     const float pct = std::clamp(static_cast<float>(PlayerData::health) /
                                   static_cast<float>
(PlayerData::max_health), 0.f, 1.f);
  _hp_fill.setSize({_hp_back.getSize().x * pct, _hp_back.getSize().y});
  _hp_text.setString("HP " + std::to_string(PlayerData::health) + " / " +
                     std::to_string(PlayerData::max_health));
  _potion_counts[0].setString("x" + 
std::to_string(PlayerData::count(ItemType::RedPotion)));
  _potion_counts[1].setString("x" + 
std::to_string(PlayerData::count(ItemType::BluePotion)));
  _potion_counts[2].setString("x" + 
std::to_string(PlayerData::count(ItemType::GreenPotion)));
  _room_text.setString(room_name);
  centre_origin(_room_text);
  _room_text.setPosition(param::game_width / 2.f, 46.f);
  for (size_t i = 0; i < _slots.size(); ++i) {
    const bool sel = static_cast<int>(i) == PlayerData::selected;
    _slots[i].setOutlineThickness(sel ? 4.f : 2.f);
    _slots[i].setOutlineColor(sel ? sf::Color(255, 220, 120) : sf::Color(90, 
80, 110));
    const auto &item = PlayerData::bag[i];
    _slot_used[i] = item.has_value();
    if (item) _slot_icons[i].setTextureRect(tile_rect(item->sprite));
  }
  const auto &sel_item = PlayerData::bag[static_cast<size_t>
(PlayerData::selected)];
  _item_text.setString(sel_item ? sel_item->name : "(empty slot)");
  const sf::FloatRect b = _item_text.getLocalBounds();
  _item_text.setPosition(param::game_width - 40.f - b.width, 84.f);
  if (_message_timer > 0.f) _message_timer -= dt;
}
void Hud::render() {
  Renderer::queue(&_band, Renderer::UI);
  Renderer::queue(&_hp_back, Renderer::UI);
  Renderer::queue(&_hp_fill, Renderer::UI);
  Renderer::queue(&_hp_text, Renderer::UI);
  for (const auto &c : _potion_icons) Renderer::queue(&c, Renderer::UI);
  for (const auto &t : _potion_counts) Renderer::queue(&t, Renderer::UI);
  Renderer::queue(&_room_text, Renderer::UI);
for (const auto &s : _slots) Renderer::queue(&s, Renderer::UI);
for (size_t i = 0; i < _slot_icons.size(); ++i) {
if (_slot_used[i]) Renderer::queue(&_slot_icons[i], Renderer::UI);
}
Renderer::queue(&_item_text, Renderer::UI);
if (_message_timer > 0.f) Renderer::queue(&_message, Renderer::OVERLAY);
}
void Hud::show_message(const std::string &msg, float seconds) {
_message.setString(msg);
centre_origin(_message);
_message.setPosition(param::game_width / 2.f, param::hud_height + 50.f);
_message_timer = seconds;
}