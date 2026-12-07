// physics.cpp - see physics.hpp, lab 6, lab 7
// this is the code behind each tool listed in the header

#include "physics.hpp"

// the header said these exist, these lines actually create them
// the world starts as no world, and no time has built up
b2WorldId Physics::_world_id = b2_nullWorldId;
float Physics::_accumulator = 0.f;

// Setup

// makes the Box2D world, called first in main, as bodies can't be made without a world to put them in
void Physics::initialise()
{
    // start from Box2D's default world settings
    b2WorldDef world_def = b2DefaultWorldDef();

    // gravity set to 0, otherwise the wizard would slide to the bottom of the screen
    world_def.gravity = b2Vec2{0.0f, gravity};

    // make the world and remember its id
    _world_id = b2CreateWorld(&world_def);

    // no time has built up yet
    _accumulator = 0.f;
}

// destroys the world
void Physics::shutdown()
{
    // if the world exists, destroy it
    if (b2World_IsValid(_world_id))
    {
        b2DestroyWorld(_world_id);
    }

    // go back to no world
    _world_id = b2_nullWorldId;
}

// Every frame

// moves the physics forward at a fixed 60 steps a second
// the accumulator is like a savings jar for time, each frame's time goes in
// and for every full 60th of a second saved up, it does one physics step
// so the physics moves the same amount on a fast or slow computer
void Physics::update(const float &dt)
{
    // if there is no world, do nothing
    if (!b2World_IsValid(_world_id))
        return;

    // add the time since the last frame to the time we have saved up
    _accumulator += dt;

    // steps = how many physics steps we have done this frame
    int steps = 0;

    // while we have at least one step's worth of time saved up, and have done fewer than 5
    while (_accumulator >= time_step && steps < 5)
    {
        // do one physics step of exactly a 60th of a second
        b2World_Step(_world_id, time_step, sub_step_count);

        // take that time off what we have saved up
        _accumulator -= time_step;
        ++steps;
    }

    // fail-safe, if we hit the limit of 5, throw the rest of the saved time away
    // this stops one long freeze from making the game fall further and further behind
    if (steps == 5)
        _accumulator = 0.f;
}

// Asking about the world

// gives back the id of our world
b2WorldId Physics::get_world_id()
{
    return _world_id;
}

// gives back true if the world exists
bool Physics::is_running()
{
    return b2World_IsValid(_world_id);
}

// gives back what touched what in the last step
b2ContactEvents Physics::get_contact_events()
{
    return b2World_GetContactEvents(_world_id);
}

// Converting between pixels and metres

// metres to pixels, multiply by 30
sf::Vector2f Physics::bv2_to_sv2(const b2Vec2 &in)
{
    return {in.x * physics_scale, in.y * physics_scale};
}

// pixels to metres, divide by 30
b2Vec2 Physics::sv2_to_bv2(const sf::Vector2f &in)
{
    return {in.x * physics_scale_inv, in.y * physics_scale_inv};
}

// flips y, the height of the game minus y
sf::Vector2f Physics::invert_height(const sf::Vector2f &in, float game_height)
{
    return {in.x, game_height - in.y};
}