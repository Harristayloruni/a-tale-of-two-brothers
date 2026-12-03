// chapter 6 checkpoint - Box2D walls, a physics-driven wizard and a rat you can push
#include "audio.hpp"
#include "engine.hpp"
#include "graphics_cmps.hpp"
#include "input.hpp"
#include "level_system.hpp"
#include "physics.hpp"
#include "physics_cmps.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "settings.hpp"

// lets us write ls instead of LevelSystem
using ls = LevelSystem;

// turns a tile number into its square in the tileset image
// the image is 12 tiles wide and each tile is 16 by 16 pixels
sf::IntRect tile(int index)
{
    return {(index % 12) * 16, (index / 12) * 16, 16, 16};
}

// closes the game when Menu is pressed, until we have a pause menu
class QuitComponent : public Component
{
public:
    explicit QuitComponent(Entity *p) : Component(p) {}

    void update(const float &) override
    {
        // if Menu was pressed this frame, close the game
        if (Input::was_pressed(Action::Menu))
            GameSystem::quit();
    }
    void render() override {}
};

class TestScene : public Scene
{
public:
    // ask GameSystem to step physics for this scene
    TestScene()
    {
        _uses_physics = true;
    }

    void load() override
    {
        // set up and load the room, same as chapter 5
        ls::set_offset({0.f, 120.f});
        ls::set_texture(Resources::get<sf::Texture>("img/tilemap_packed.png").get());
        for (auto t : {ls::EMPTY, ls::START, ls::ENEMY, ls::BOSS, ls::CHEST, ls::NPC, ls::WAYPOINT})
        {
            ls::set_tile_rects(t, {tile(48), tile(48), tile(48), tile(49)});
        }
        ls::set_tile_rects(ls::WALL, {tile(40)});
        ls::set_tile_rects(ls::END, {tile(33)});
        ls::load_level("resources/levels/level1_room1.txt", 64.f);

        // make one invisible box for each rectangle of wall tiles, lab 7
        for (const auto &rect : ls::get_groups(ls::WALL))
        {
            // size = how big the rectangle is in pixels
            const sf::Vector2f size(rect.size.x * 64.f, rect.size.y * 64.f);

            // put an entity in the middle of the rectangle and give it a box that never moves
            auto wall = make_entity();
            wall->set_position(ls::get_tile_position(rect.top_left) + size * 0.5f);
            wall->add_component<StaticColliderComponent>(size);
        }

        // make the wizard, with a circle body driven by Input
        auto wizard = make_entity();
        wizard->set_position(ls::get_start_position());
        wizard->add_component<SpriteComponent>("img/tilemap_packed.png", tile(84))->set_scale(4.f);
        wizard->add_component<PlayerPhysicsComponent>(22.f, 320.f);
        wizard->add_component<QuitComponent>();

        // make a rat, with a circle body that nothing controls
        auto rat = make_entity();
        rat->set_position(ls::get_tile_center({8, 3}));
        rat->add_component<SpriteComponent>("img/tilemap_packed.png", tile(123))->set_scale(4.f);
        auto body = rat->add_component<PhysicsComponent>(true);
        body->create_circle_shape(22.f, 1.f, 0.f, 0.f);

        // it slides to a stop after being pushed
        body->set_linear_damping(4.f);
    }

    void render() override
    {
        // draw the room first
        ls::render(Renderer::get_window());

        // then the entities on top
        Scene::render();
    }
};

// the order matters
// Physics starts before any scene makes bodies
// the scene unloads (bodies destroyed) before Physics shuts down (world destroyed)
int main()
{
    Settings::load();
    Input::initialise();
    Audio::initialise();
    Physics::initialise();
    GameSystem::set_debug_font("fonts/RobotoMono-Regular.ttf"); // F3 overlay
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
