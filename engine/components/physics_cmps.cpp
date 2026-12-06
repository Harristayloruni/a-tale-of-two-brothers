// physics_cmps.cpp - see physics_cmps.hpp
// this is the code behind each tool listed in the header

#include "physics_cmps.hpp"
#include "input.hpp"
#include "math.hpp"
#include "physics.hpp"
#include <algorithm>

// lets us write ph instead of Physics
using ph = Physics;

// PhysicsComponent

// makes the body
PhysicsComponent::PhysicsComponent(Entity *p, bool dynamic) : Component(p), _dynamic(dynamic)
{
    // start from Box2D's default body settings, lab 6
    b2BodyDef body_def = b2DefaultBodyDef();

    // if dynamic it is a body that moves, otherwise a body that never moves
    body_def.type = _dynamic ? b2_dynamicBody : b2_staticBody;

    // put the body where the entity is, turned from pixels into metres
    body_def.position = ph::sv2_to_bv2(p->get_position());

    // characters never spin when they bump into things, lab 7
    body_def.fixedRotation = true;

    // make the body in our world and remember its id
    _body_id = b2CreateBody(ph::get_world_id(), &body_def);
}

// destroys the body, everything made in Box2D has to be destroyed, lab 6
PhysicsComponent::~PhysicsComponent()
{
    // if the world still exists and the body is real, destroy it
    // destroying a body destroys its shapes too
    if (ph::is_running() && b2Body_IsValid(_body_id))
    {
        b2DestroyBody(_body_id);
    }

    // go back to no body and no shape
    _body_id = b2_nullBodyId;
    _shape_id = b2_nullShapeId;
}

// every frame, the body is in charge of where the entity is
// ask Box2D where the body is, turn it into pixels, and put the entity there
void PhysicsComponent::update(const float &)
{
    _parent->set_position(ph::bv2_to_sv2(b2Body_GetPosition(_body_id)));
}

// fills in the settings every shape needs
void PhysicsComponent::_create_shape_def(b2ShapeDef &def, float density, float friction,
                                         float restitution) const
{
    // start from Box2D's default shape settings
    def = b2DefaultShapeDef();

    // only bodies that move have weight
    def.density = _dynamic ? density : 0.f;
    def.material.friction = friction;
    def.material.restitution = restitution;
}

// gives the body a box shape
void PhysicsComponent::create_box_shape(const sf::Vector2f &size, float density, float friction,
                                        float restitution)
{
    b2ShapeDef def;
    _create_shape_def(def, density, friction, restitution);

    // half = half the width and height, in metres, Box2D measures boxes from the middle
    const b2Vec2 half = ph::sv2_to_bv2(size * 0.5f);

    // make the box and attach it to the body, lab 6
    b2Polygon polygon = b2MakeBox(half.x, half.y);
    _shape_id = b2CreatePolygonShape(_body_id, &def, &polygon);
}

// gives the body a circle shape
void PhysicsComponent::create_circle_shape(float radius, float density, float friction,
                                           float restitution)
{
    b2ShapeDef def;
    _create_shape_def(def, density, friction, restitution);

    // a circle in the middle of the body, with its radius turned into metres
    b2Circle circle;
    circle.center = b2Vec2{0.f, 0.f};
    circle.radius = radius * ph::physics_scale_inv;

    // attach it to the body
    _shape_id = b2CreateCircleShape(_body_id, &def, &circle);
}

// gives the body a tall pill shape, lab 7
void PhysicsComponent::create_capsule_shape(const sf::Vector2f &size, float density,
                                            float friction, float restitution)
{
    b2ShapeDef def;
    _create_shape_def(def, density, friction, restitution);

    // s = the size in metres
    const b2Vec2 s = ph::sv2_to_bv2(size);

    // a pill is two circles joined together, one near the top and one near the bottom
    b2Capsule capsule;
    capsule.center1 = {0, s.y * 0.5f - s.x * 0.5f};
    capsule.center2 = {0, -s.y * 0.5f + s.x * 0.5f};
    capsule.radius = s.x * 0.5f;

    // attach it to the body
    _shape_id = b2CreateCapsuleShape(_body_id, &def, &capsule);
}

// gives the body a shove
void PhysicsComponent::impulse(const sf::Vector2f &i)
{
    b2Body_ApplyLinearImpulseToCenter(_body_id, ph::sv2_to_bv2(i), true);
}

// moves the body straight to a position
void PhysicsComponent::teleport(const sf::Vector2f &pos)
{
    // move the body there
    b2Body_SetTransform(_body_id, ph::sv2_to_bv2(pos), b2Rot_identity);

    // stop it moving
    b2Body_SetLinearVelocity(_body_id, b2Vec2{0.f, 0.f});

    // move the entity there too
    _parent->set_position(pos);
}

// slows the body down
void PhysicsComponent::dampen(const sf::Vector2f &s)
{
    // get the body's speed, multiply it, and give it back
    b2Vec2 vel = b2Body_GetLinearVelocity(_body_id);
    vel.x *= s.x;
    vel.y *= s.y;
    b2Body_SetLinearVelocity(_body_id, vel);
}

// sets how fast the body is moving, turned from pixels into metres
void PhysicsComponent::set_velocity(const sf::Vector2f &v)
{
    b2Body_SetLinearVelocity(_body_id, ph::sv2_to_bv2(v));
}

// gives back how fast the body is moving, turned from metres into pixels
sf::Vector2f PhysicsComponent::get_velocity() const
{
    return ph::bv2_to_sv2(b2Body_GetLinearVelocity(_body_id));
}

// if the shape is real, change how grippy it is
void PhysicsComponent::set_friction(float f)
{
    if (b2Shape_IsValid(_shape_id))
        b2Shape_SetFriction(_shape_id, f);
}

// if the shape is real, change how bouncy it is
void PhysicsComponent::set_restitution(float r)
{
    if (b2Shape_IsValid(_shape_id))
        b2Shape_SetRestitution(_shape_id, r);
}

// changes how quickly the body slows down on its own
void PhysicsComponent::set_linear_damping(float d)
{
    b2Body_SetLinearDamping(_body_id, d);
}

// turns the body's collision on or off
void PhysicsComponent::set_enabled(bool enabled)
{
    if (enabled)
        b2Body_Enable(_body_id);
    else
        b2Body_Disable(_body_id);
}

// fills the list with what the body is touching, gives back how many
int PhysicsComponent::get_contacts(std::array<b2ContactData, 10> &contacts) const
{
    return b2Body_GetContactData(_body_id, contacts.data(), static_cast<int>(contacts.size()));
}

// gives back the id of the body
b2BodyId PhysicsComponent::get_body_id() const
{
    return _body_id;
}

// gives back the id of the shape
const b2ShapeId &PhysicsComponent::get_shape_id() const
{
    return _shape_id;
}

// PlayerPhysicsComponent

// the wizard gets a dynamic body with a circle shape, dynamic means it can move
// circle shapes allow the wizard to slide smoothly around corners instead of catching on the edges of walls
// and the bounce is 0, so he doesn't bounce off walls and the rat when he hits them
PlayerPhysicsComponent::PlayerPhysicsComponent(Entity *p, float radius, float max_speed)
    : PhysicsComponent(p, true), _max_speed(max_speed), _accel_time(0.08f)
{
    create_circle_shape(radius, 1.f, 0.f, 0.f);
}

// every frame, the wizard's input sets his velocity and Box2D moves him
// so the wizard slides along walls instead of stopping dead
void PlayerPhysicsComponent::update(const float &dt)
{
    // input = which way the player is pushing, or nothing if control is turned off
    const sf::Vector2f input = _input_enabled ? Input::get_move_vector() : sf::Vector2f(0.f, 0.f);

    // v = how fast the body is moving right now
    sf::Vector2f v = get_velocity();

    // if the player is pushing a direction
    if (input.x != 0.f || input.y != 0.f)
    {
        // target = the speed we want, the direction times top speed
        const sf::Vector2f target = input * _max_speed;

        // t = how much of the gap to close this frame, never more than all of it
        const float t = std::min(1.f, dt / _accel_time);

        // move v part of the way towards the target, quick but not instant
        v += (target - v) * t;
    }
    // if the player is not pushing anything
    else
    {
        // slow down fast, lab 7 does this for x only, top-down needs both
        v *= 0.75f;

        // if nearly stopped, stop completely
        if (math::length(v) < 5.f)
            v = {0.f, 0.f};
    }

    // never go faster than top speed, lab 7
    set_velocity(math::clamp_length(v, _max_speed));

    // copy the body's position onto the entity
    PhysicsComponent::update(dt);
}

// changes the top speed
void PlayerPhysicsComponent::set_max_speed(float s)
{
    _max_speed = s;
}

// turns player control on or off
void PlayerPhysicsComponent::set_input_enabled(bool enabled)
{
    _input_enabled = enabled;

    // if control was turned off, stop the body
    if (!enabled)
        set_velocity({0.f, 0.f});
}

// StaticColliderComponent

// walls are static box bodies built from the tile level, static means they never move, values from lab 7
// following lab 7, neighbouring wall tiles are joined into bigger rectangles first with get_groups,
// so there are fewer shapes for Box2D to check each frame
// the walls keep a small bounce of 0.2, reduced from 1.0 in lab 6
StaticColliderComponent::StaticColliderComponent(Entity *p, const sf::Vector2f &size)
    : PhysicsComponent(p, false)
{
    create_box_shape(size, 0.f, 0.8f, 0.2f);
}