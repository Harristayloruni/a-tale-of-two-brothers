// scene_settings.cpp - options menu.
// Coursework "Usability options": remappable controls, controller support,
// graphics options (resolution & window mode); "User preference saving/
// loading from disk". GDD: "All keys will have the remappable options in the
// settings menu" and "Bindings must be saved".
#include "audio.hpp"
#include "game_parameters.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "scenes.hpp"
#include "settings.hpp"
#include <algorithm>
using param = Parameters;
namespace {
// Row layout of the menu
enum Row {
RES = 0, MODE, VSYNC, MUSIC, SFX,
BIND_FIRST, // one row per action follows
BIND_LAST = BIND_FIRST + static_cast<int>(Action::Count) - 1,
RESET, APPLY_BACK
};
} // namespace
void SettingsScene::load() {
  auto font = Resources::get<sf::Font>(param::font);
  _title = sf::Text("Settings", *font, 64);
  _title.setFillColor(sf::Color(235, 205, 130));
  centre_origin(_title);
  _title.setPosition(param::game_width / 2.f, 70.f);
  _help.setFont(*font);
  _help.setCharacterSize(24);
  _help.setFillColor(sf::Color(160, 155, 180));
  std::vector<std::string> rows(APPLY_BACK + 1, "");
  _menu.set_items(rows, {param::game_width / 2.f, 560.f}, 30, 52.f);
}
void SettingsScene::on_enter() {
  _resolutions = Settings::get_supported_resolutions();
  const auto res = Settings::get_resolution();
  auto it = std::find(_resolutions.begin(), _resolutions.end(), res);
  _res_index = it == _resolutions.end() ? 0 : static_cast<size_t>(it - 
_resolutions.begin());
  _mode = Settings::get_window_mode();
  _vsync = Settings::get_vsync();
  _video_dirty = false;
  _menu.set_selected(0);
  _refresh_text();
}
void SettingsScene::set_return_scene(const std::shared_ptr<Scene> &scene) { 
_return_scene = scene; }
void SettingsScene::_refresh_text() {
  const auto r = _resolutions.empty() ? Settings::get_resolution() : 
_resolutions[_res_index];
  _menu.set_item_text(RES, "Resolution:   < " + std::to_string(r.x) + " x " + 
std::to_string(r.y) + " >");
  _menu.set_item_text(MODE, "Window mode:  < " + 
Settings::window_mode_name(_mode) + " >");
  _menu.set_item_text(VSYNC, std::string("VSync:        < ") + (_vsync ? "On" 
: "Off") + " >");
  _menu.set_item_text(MUSIC, "Music volume: < " + 
std::to_string(static_cast<int>(Audio::get_music_volume())) + " >");
  _menu.set_item_text(SFX, "SFX volume:   < " +
    std::to_string(static_cast<int>(Audio::get_sfx_volume())) + " >");
  for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
    const auto a = static_cast<Action>(i);
    std::string txt = Input::action_name(a) + ":  " + Input::binding_text(a);
    if (Input::is_rebinding() && _menu.get_selected() == BIND_FIRST + i) {
      txt = Input::action_name(a) + ":  press a key / pad button... (Esc cancels)";
    }
    _menu.set_item_text(static_cast<size_t>(BIND_FIRST + i), txt);
  }
  _menu.set_item_text(RESET, "Reset controls to default");
  _menu.set_item_text(APPLY_BACK, _video_dirty ? "Apply & Back" : "Save & Back");
  _help.setString("Up/Down select    Left/Right change    " +
                  Input::key_name(Input::get_key(Action::Interact)) +
                  " on a control: rebind key  (hold Shift: rebind pad button)");
  centre_origin(_help);
  _help.setPosition(param::game_width / 2.f, param::game_height - 50.f);
}
void SettingsScene::_change(int row, int direction) {
  switch (row) {
  case RES:
    if (!_resolutions.empty()) {
      _res_index = (_res_index + _resolutions.size() + static_cast<size_t>
(direction)) % _resolutions.size();
      _video_dirty = true;
    }
    break;
  case MODE:
    _mode = static_cast<WindowMode>((static_cast<int>(_mode) + 3 + direction) 
% 3);
    _video_dirty = true;
    break;
  case VSYNC:
    _vsync = !_vsync;
    _video_dirty = true;
    break;
  case MUSIC:
    Audio::set_music_volume(Audio::get_music_volume() + 10.f * 
static_cast<float>(direction));
    break;
     case SFX:
    Audio::set_sfx_volume(Audio::get_sfx_volume() + 10.f * static_cast<float>
(direction));
    Audio::play_sound(param::sfx_hit);
    break;
  default:
    break;
  }
}
void SettingsScene::update(const float &dt) {
  if (Input::is_rebinding()) { // waiting for the new key/button
    _refresh_text();
    Scene::update(dt);
    return;
  }
  const int row = _menu.get_selected();
  if (Input::was_pressed(Action::Left)) _change(row, -1);
  if (Input::was_pressed(Action::Right)) _change(row, +1);
  const int chosen = _menu.update();
  if (chosen >= RES && chosen <= SFX) {
    _change(chosen, +1);
  } else if (chosen >= BIND_FIRST && chosen <= BIND_LAST) {
    const bool pad = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || 
Input::using_controller();
    Input::begin_rebind(static_cast<Action>(chosen - BIND_FIRST), pad);
  } else if (chosen == RESET) {
    Input::reset_defaults();
  } else if (chosen == APPLY_BACK || Input::was_pressed(Action::Menu)) {
    if (_video_dirty && !_resolutions.empty()) {
      Settings::set_resolution(_resolutions[_res_index]);
      Settings::set_window_mode(_mode);
      Settings::set_vsync(_vsync);
      GameSystem::apply_video_settings();
    }
    Input::save_to_settings();
    Settings::save(); // write to disk
    GameSystem::set_active_scene(_return_scene ? _return_scene : 
std::static_pointer_cast<Scene>(Scenes::menu));
  }
  _refresh_text();
  Scene::update(dt);
  }
void SettingsScene::render() {
Renderer::queue(&_title, Renderer::UI);
Renderer::queue(&_help, Renderer::UI);
_menu.render(Renderer::UI);
Scene::render();
}