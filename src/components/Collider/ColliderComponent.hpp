#pragma once

#include "components/Component.hpp"

class CircleCollider;
class RectCollider;

struct CollisionManifold
{
    GameObject *object1;
    GameObject *object2;

    raylib::Vector2 normal;
    raylib::Vector2 contactPoint;
    float penetration;
};

class ColliderComponent : public Component<ColliderComponent>
{
protected:
    raylib::Vector2 m_offset;
    std::vector<unsigned int> m_collidersCompId;
    raylib::Color m_debugColor;

    float m_staticFriction = 0.6f;
    float m_dynamicFriction = 0.4f;

    void ClearCollision();

public:
    ColliderComponent();
    ~ColliderComponent();

    virtual void Init(GameObject *owner);
    virtual void OnUpdate();
    virtual void Destroy();

    virtual CollisionInfo *GetColInfo() = 0;
    virtual float GetMomentOfInertia() = 0;

    static std::vector<CollisionManifold> GetAllCollisions();
    virtual CollisionManifold IsColliding(ColliderComponent *other) = 0;
    virtual CollisionManifold IsColliding(CircleCollider *other) = 0;
    virtual CollisionManifold IsColliding(RectCollider *other) = 0;

    void SetActive(bool active) override;

    raylib::Vector2 GetPos();

    void HandleCollisionState(bool curColState, ColliderComponent *other);

    void RemoveColliderUID(size_t uid);

    virtual void DrawDebug() = 0;
};