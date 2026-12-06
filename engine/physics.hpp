// physics.hpp - a wrapper around the Box2D physics library
// lab 6 - making the world, turning pixels into metres and back
// lab 7 - the Physics class in the engine
//
// the problem: chapter 5 only checked the centre point of the wizard against wall tiles,
// so he overlapped walls, stopped dead and went straight through other objects like the rat
// the fix: Box2D, a ready-made physics library, it gives everything an invisible shape
// that closely matches its size and stops the shapes overlapping
//
// I altered what was in the labs to suit our game:
// gravity is 0, as top-down dungeon games rarely require any gravity (lab 7 uses -9.8 for a platformer)
// y is not flipped, the lab only did this because of gravity, so we pass y straight through
// the time step is fixed, so collisions behave the same on a fast or slow computer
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

    // Box2D works in metres rather than pixels, so positions are converted, 30 pixels = 1 metre, lab 6
    // this keeps the sizes of the wizard and walls in a range Box2D handles well
    static constexpr float physics_scale = 30.0f;

    // 1 divided by 30, used to go from pixels to metres
    static constexpr float physics_scale_inv = 1.0f / physics_scale;

    // how many smaller steps Box2D splits each step into, lab 7
    static constexpr int sub_step_count = 4;

    // the world always steps at a fixed rate of a 60th of a second, lab 7
    static constexpr float time_step = 1.0f / 60.0f;

    // top-down game, so no gravity, there's no down when you're looking from above
    static constexpr float gravity = 0.0f;

private:
    // the id of our world
    static b2WorldId _world_id;

    // time that has passed but has not been used for a physics step yet
    static float _accumulator;
};