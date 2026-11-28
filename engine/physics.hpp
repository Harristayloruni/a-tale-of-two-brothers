// physics.hpp - a wrapper around the Box2D physics library
// lab 6 - making the world, turning pixels into metres and back
// lab 7 - the Physics class in the engine
//
// what is different for our top-down game:
// gravity is 0, lab 7 uses -9.8 for a platformer, a top-down dungeon has no down
// y is not flipped, lab 6 flips it because Box2D's y goes up and the screen's goes down,
// that only matters when there is gravity, so we pass y straight through
// the time step is fixed, so physics behaves the same at 30, 60 or 144 fps
//
// this file is the list of physics tools, the code behind them is in physics.cpp

// only include this header once per build
#pragma once
#include <SFML/System/Vector2.hpp>
#include <box2d/box2d.h>

// groups all the physics functions under one name
// everything is static because the game only has one physics world,
// so you call Physics::update() and never create a Physics object
class Physics
{
public:
    // static only, never create one
    Physics() = delete;

    // Setup

    // make the Box2D world
    static void initialise();

    // destroy the world, everything Box2D makes has to be destroyed, lab 6
    static void shutdown();

    // Every frame

    // move the physics forward by the time that has passed
    static void update(const float &dt);

    // Asking about the world

    // which world are we using? Box2D hands out an id, not an object
    static b2WorldId get_world_id();

    // does the world exist right now?
    static bool is_running();

    // what touched what in the last step? lab 7
    static b2ContactEvents get_contact_events();

    // Converting between pixels and metres
    // the screen works in pixels, Box2D works in metres

    // turn a Box2D position in metres into pixels
    static sf::Vector2f bv2_to_sv2(const b2Vec2 &in);

    // turn a position in pixels into Box2D metres
    static b2Vec2 sv2_to_bv2(const sf::Vector2f &in);

    // flip y, not used with zero gravity, kept in case we ever need it
    static sf::Vector2f invert_height(const sf::Vector2f &in, float game_height);

    // Settings that never change

    // 30 pixels = 1 metre, lab 6
    static constexpr float physics_scale = 30.0f;

    // 1 divided by 30, used to go from pixels to metres
    static constexpr float physics_scale_inv = 1.0f / physics_scale;

    // how many smaller steps Box2D splits each step into, lab 7
    static constexpr int sub_step_count = 4;

    // how long one physics step is, a 60th of a second, lab 7
    static constexpr float time_step = 1.0f / 60.0f;

    // top-down game, so no gravity
    static constexpr float gravity = 0.0f;

private:
    // the id of our world
    static b2WorldId _world_id;

    // time that has passed but has not been used for a physics step yet
    static float _accumulator;
};