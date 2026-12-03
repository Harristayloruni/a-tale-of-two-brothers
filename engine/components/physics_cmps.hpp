// physics_cmps.hpp - components that connect entities to the Box2D world
// lab 6 - making a body and a box shape
// lab 7 - PhysicsComponent, PlayerPhysicsComponent, and a static body for level tiles
//
// what is different for our top-down game:
// the player moves in 8 directions using the Input move vector, not left, right and jump
// the lab's PlatformComponent is renamed StaticColliderComponent, used for walls and locked doors
//
// this file is the list of physics component tools, the code behind them is in physics_cmps.cpp

// only include this header once per build
#pragma once
#include "ecm.hpp"
#include <SFML/System/Vector2.hpp>
#include <array>
#include <box2d/box2d.h>

// gives an entity a body in the physics world
// dynamic = true means it can move (wizard, rat), false means it never moves (walls)
class PhysicsComponent : public Component
{
public:
    // make the body at the entity's position
    PhysicsComponent(Entity *p, bool dynamic);

    // destroy the body when the component is destroyed
    ~PhysicsComponent() override;

    // every frame, copy the body's position onto the entity
    void update(const float &dt) override;
    void render() override {}

    // Shapes
    // the shape is the outline that bumps into things
    // density = how heavy, friction = how grippy, restitution = how bouncy

    // give the body a box shape, lab 7
    void create_box_shape(const sf::Vector2f &size, float density = 1.f, float friction = 0.f,
                          float restitution = 0.f);

    // give the body a circle shape, added
    void create_circle_shape(float radius, float density = 1.f, float friction = 0.f,
                             float restitution = 0.f);

    // give the body a tall pill shape, lab 7
    void create_capsule_shape(const sf::Vector2f &size, float density = 1.f, float friction = 0.f,
                              float restitution = 0.f);

    // Moving the body
    // speeds are in pixels per second

    // give the body a shove, lab 7
    void impulse(const sf::Vector2f &i);

    // move the body straight to a position, lab 7
    void teleport(const sf::Vector2f &pos);

    // slow the body down by multiplying its speed, lab 7
    void dampen(const sf::Vector2f &s);

    // set how fast the body is moving
    void set_velocity(const sf::Vector2f &v);

    // how fast is the body moving?
    sf::Vector2f get_velocity() const;

    // Settings

    void set_friction(float f);
    void set_restitution(float r);

    // how quickly the body slows down on its own
    void set_linear_damping(float d);

    // turn the body's collision on or off without destroying it, added
    void set_enabled(bool enabled);

    // Asking about the body

    // what is this body touching right now? gives back how many things, lab 7
    int get_contacts(std::array<b2ContactData, 10> &contacts) const;

    // the ids Box2D gave us for the body and its shape
    b2BodyId get_body_id() const;
    const b2ShapeId &get_shape_id() const;

protected:
    // the id of the body, starts as no body
    b2BodyId _body_id = b2_nullBodyId;

    // the id of the shape, starts as no shape
    b2ShapeId _shape_id = b2_nullShapeId;

    // can this body move?
    const bool _dynamic;

    // fills in the settings every shape needs
    void _create_shape_def(b2ShapeDef &def, float density, float friction, float restitution) const;
};

// the player's movement, lab 7, changed for top-down
// it is a PhysicsComponent with a circle shape that is driven by the Input system
class PlayerPhysicsComponent : public PhysicsComponent
{
public:
    PlayerPhysicsComponent() = delete;

    // radius = the size of the circle, max_speed = top speed in pixels per second
    PlayerPhysicsComponent(Entity *p, float radius, float max_speed);

    // every frame, read the Input and set the body's speed
    void update(const float &dt) override;

    void set_max_speed(float s);

    // turn player control on or off, e.g. while a dialogue box is open
    void set_input_enabled(bool enabled);

protected:
    // top speed in pixels per second
    float _max_speed;

    // how many seconds it takes to reach top speed
    float _accel_time;

    // is the player allowed to move right now?
    bool _input_enabled = true;
};

// a box that never moves, for walls and locked doors, lab 7
class StaticColliderComponent : public PhysicsComponent
{
public:
    StaticColliderComponent() = delete;

    // size = the width and height of the box in pixels
    StaticColliderComponent(Entity *p, const sf::Vector2f &size);
};