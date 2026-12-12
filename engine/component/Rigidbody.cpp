#include "Rigidbody.h"
#include "component/Collider.h"
#include "core/Engine.h"
#include "lua/GameObjectHandle.h"
#include "physics/Wrapper.h"
#include "scene/GameObject.h"
#include "utils/math/vector.h"

void Rigidbody::OnCreate() {

    if (bodyType == BodyType::Dynamic && owner->getParent()) {
        std::cerr
            << "Rigidbody cannot be added to a child GameObject: "
            << owner->name
            << std::endl;
    
        return;
    }
    
    transform = owner->getComponent<Transform>();
    collider = owner->getComponent<BoxCollider>();

    if (collider && collider->ownsPhysicsBody) {
        physics->deleteBody(collider->object);
        collider->ownsPhysicsBody = false;
    }

    const bool hasCollider = (collider != nullptr);
    const bool isTrig = hasCollider ? collider->isTrigger : false;

    object = physics->createBody(
        bodyType,
        transform->getWorldPosition(),
        hasCollider ? collider->size : Vector2{0, 0},
        density,
        friction,
        hasCollider,
        isTrig,
        GameObjectHandle(owner->id)
    );

    if (velocity.x != 0.0f || velocity.y != 0.0f) {
        physics->setVelocity(&object, velocity);
    }
}

void Rigidbody::setBodyType(BodyType type) {
    bodyType = type;
    physics->setBodyType(&object, type);
}

void Rigidbody::Update(const float) {
    transform->setWorldPosition(physics->getPosition(&object));
    velocity = physics->getVelocity(&object);

    constexpr float kRadToDeg = 57.29577951308232f;
    transform->setLocalRotation(
        physics->getRotation(&object) * kRadToDeg
    );
}

Vector2Ref Rigidbody::getVelocityRef() {
    // Capture a handle, not `this`.
    GameObjectHandle handle(owner->id);
    return Vector2Ref(
        [handle]() -> Vector2 {
            GameObject* go = handle.resolve();
            if (!go) return Vector2{0, 0};
            Rigidbody* rb = go->getComponent<Rigidbody>();
            if (!rb) return Vector2{0, 0};
            return rb->velocity;
        },
        [handle](const Vector2& v) {
            GameObject* go = handle.resolve();
            if (!go) return;
            Rigidbody* rb = go->getComponent<Rigidbody>();
            if (!rb) return;
            rb->setVelocity(v);
        }
    );
}

float Rigidbody::getRotation() const {
    return physics->getRotation(const_cast<Object*>(&object));
}

void Rigidbody::setRotation(float radians) {
    physics->setRotation(&object, radians);
}

void Rigidbody::OnDestroy() {
    physics->deleteBody(object);
}

void Rigidbody::setDensity(float value) {
    density = value;
    physics->setShapeDensity(&object, value);
}

void Rigidbody::setFriction(float value) {
    friction = value;
    physics->setShapeFriction(&object, value);
}

void Rigidbody::setVelocity(Vector2 value) {
    velocity = value;
    physics->setVelocity(&object, value);
}

void Rigidbody::applyImpulse(Vector2 impulse) {
    physics->applyImpulse(&object, impulse);
}

void Rigidbody::setPosition(Vector2 value) {
    transform->setWorldPosition(value);
    physics->setPosition(&object, value);
}

void Rigidbody::DeSerialize(const Json& j) {
    if (j.has("velocity")) {
        Json velocityJson = j.getObject("velocity");
        velocity.x = velocityJson.get<float>("x", 0.0f);
        velocity.y = velocityJson.get<float>("y", 0.0f);
    }
    density = j.get<float>("density", 1.0f);
    friction = j.get<float>("friction", 1.0f);
    
    std::string type = j.get<std::string>("bodyType", "static");
    if (type == "dynamic") bodyType = BodyType::Dynamic;
    else if (type == "kinematic") bodyType = BodyType::Kinematic;
    else bodyType = BodyType::Static;
}