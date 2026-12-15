#pragma once

#include "components/Collider/ColliderComponent.hpp"

class RectCollider : public ColliderComponent
{
    raylib::Vector2 m_size;

protected:
    virtual CollisionManifold IsColliding(ColliderComponent *other);
    virtual CollisionManifold IsColliding(RectCollider *other);
    virtual CollisionManifold IsColliding(CircleCollider *other);

public:
    RectCollider(raylib::Vector2 size, raylib::Vector2 offset = raylib::Vector2());
    ~RectCollider();

    virtual CollisionInfo *GetColInfo() override;
    virtual void Init(GameObject *owner);
    virtual void OnUpdate();
    virtual void Destroy();

    virtual float GetMomentOfInertia() override;

    virtual void DrawDebug() override;

    raylib::Vector2 GetSize();
};