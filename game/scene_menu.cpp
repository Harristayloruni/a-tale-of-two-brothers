// scene_menu.cpp - main menu and the win / game-over screen.
// Lab 5 "PacMan 1" MenuScene: a text drawn through the Renderer and a key to
// start. Coursework: "Main menu (Ability to quit to menu, and restart game)".
#include "audio.hpp"
#include "game_parameters.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "scenes.hpp"
#include <cmath>
using param = Parameters;
// Lab 4: static scene pointers must be defined in a .cpp
std::shared_ptr<MenuScene> Scenes::menu;
std::shared_ptr<SettingsScene> Scenes::settings;
std::shared_ptr<DungeonScene> Scenes::dungeon;
std::shared_ptr<BattleScene> Scenes::battle;
std::shared_ptr<EndScene> Scenes::end;
// ============================================================== MenuScene ====
void MenuScene::load() {
auto font = Resources::get<sf::Font>(param::font);
_title = sf::Text("A Tale of Two Brothers", *font, 96);
_title.setFillColor(sf::Color(235, 205, 130));
centre_origin(_title);
_title.setPosition(param::game_width / 2.f, 230.f);
_subtitle = sf::Text("Find your brother. Defeat the Evil Wizard.", *font, 
34);
_subtitle.setFillColor(sf::Color(180, 170, 200));
centre_origin(_subtitle);
_subtitle.setPosition(param::game_width / 2.f, 330.f);
_controls.setFont(*font);
_controls.setCharacterSize(24);
_controls.setFillColor(sf::Color(140, 135, 160));
_menu.set_items({"New Game", "Settings", "Quit"}, {param::game_width / 2.f, 
600.f});
// The two brothers either side of the menu (Kenney Tiny Dungeon sprites)
auto tex = Resources::get<sf::Texture>(param::tileset);
_good_brother = sf::Sprite(*tex, tile_rect(sprites::wizard));
_evil_brother = sf::Sprite(*tex, 
tile_rect(enemy_def(EnemyKind::EvilWizard).sprite));
for (auto *s : {&_good_brother, &_evil_brother}) s->setOrigin(8.f, 8.f);
_good_brother.setScale(14.f, 14.f);
_evil_brother.setScale(-14.f, 14.f); // facing his brother
_good_brother.setPosition(param::game_width * 0.17f, 620.f);
 _evil_brother.setPosition(param::game_width * 0.83f, 620.f);
  // A few floating "magic" orbs - just shapes, no art needed (spec: "Do not
  // depend on artwork").
  _decor.clear();
  for (int i = 0; i < 14; ++i) {
    sf::CircleShape c(6.f + static_cast<float>(i % 4) * 3.f);
    c.setFillColor(sf::Color(120, 90, 220, 70));
    _decor.push_back(c);
  }
}
void MenuScene::on_enter() {
  Audio::play_music(param::music);
  _controls.setString("Move: " + Input::key_name(Input::get_key(Action::Up)) 
+
                      Input::key_name(Input::get_key(Action::Left)) +
                      Input::key_name(Input::get_key(Action::Down)) +
                      Input::key_name(Input::get_key(Action::Right)) + " / Dpad    Interact: " +
                      Input::key_name(Input::get_key(Action::Interact)) + "    Menu: " + 
                      Input::key_name(Input::get_key(Action::Menu)) + "    Switch item: mouse wheel / LB RB    (F3: performance overlay)");
  centre_origin(_controls);
  _controls.setPosition(param::game_width / 2.f, param::game_height - 70.f);
}
void MenuScene::update(const float &dt) {
  _time += dt;
  const float bob = std::sin(_time * 2.f) * 8.f;
  _good_brother.setPosition(param::game_width * 0.17f, 620.f + bob);
  _evil_brother.setPosition(param::game_width * 0.83f, 620.f - bob);
  for (size_t i = 0; i < _decor.size(); ++i) {
    const float fi = static_cast<float>(i);
    _decor[i].setPosition(param::game_width * (0.05f + 0.07f * fi),
                          790.f + std::sin(_time * 0.8f + fi) * 70.f + 
static_cast<float>(i % 3) * 40.f);
  }
  switch (_menu.update()) {
  case 0: // New Game
    Scenes::dungeon->new_game();
     GameSystem::set_active_scene(Scenes::dungeon);
    break;
  case 1:
    Scenes::settings->set_return_scene(Scenes::menu);
    GameSystem::set_active_scene(Scenes::settings);
    break;
  case 2:
    GameSystem::quit();
    break;
  default:
    break;
  }
  Scene::update(dt);
}
void MenuScene::render() {
  for (const auto &c : _decor) Renderer::queue(&c, Renderer::BACKGROUND);
  Renderer::queue(&_good_brother, Renderer::ENTITIES);
  Renderer::queue(&_evil_brother, Renderer::ENTITIES);
  Renderer::queue(&_title, Renderer::UI);
  Renderer::queue(&_subtitle, Renderer::UI);
  Renderer::queue(&_controls, Renderer::UI);
  _menu.render(Renderer::UI);
  Scene::render();
}
// =============================================================== EndScene ====
void EndScene::load() {
  auto font = Resources::get<sf::Font>(param::font);
  _title.setFont(*font);
  _title.setCharacterSize(96);
  _body.setFont(*font);
  _body.setCharacterSize(34);
  _body.setFillColor(sf::Color(200, 195, 215));
  _menu.set_items({"Play Again", "Main Menu", "Quit"}, {param::game_width / 
2.f, 700.f});
  set_result(_won);
}
void EndScene::set_result(bool won) {
  _won = won;
  // GDD "Scoring and winning conditions"
   _title.setString(won ? "Victory" : "Game Over");
  _title.setFillColor(won ? sf::Color(240, 210, 120) : sf::Color(220, 70, 
70));
  _body.setString(won ? "The Evil Wizard falls. Beneath the dark robes... your brother.\n"
                        "          The tale of two brothers is over."
                      : "Your health reached zero. The dungeon claims another wizard.");
  centre_origin(_title);
  _title.setPosition(param::game_width / 2.f, 300.f);
  centre_origin(_body);
  _body.setPosition(param::game_width / 2.f, 450.f);
}
void EndScene::update(const float &dt) {
  switch (_menu.update()) {
  case 0:
    Scenes::dungeon->new_game();
    GameSystem::set_active_scene(Scenes::dungeon);
    break;
  case 1:
    GameSystem::set_active_scene(Scenes::menu);
    break;
  case 2:
    GameSystem::quit();
    break;
  default:
    break;
  }
  Scene::update(dt);
}
void EndScene::render() {
  Renderer::queue(&_title, Renderer::UI);
  Renderer::queue(&_body, Renderer::UI);
  _menu.render(Renderer::UI);
  Scene::render();
}