#include "components/Collider/CircleCollider.hpp"
#include "global/gameObject.hpp"
#include "components/TransformComponent.hpp"
#include "components/Collider/RectCollider.hpp"
#include "components/CameraComponent.hpp"
#include <cmath>
#include <memory>

CircleCollider::CircleCollider(float radius, raylib::Vector2 offset)
{
    m_offset = offset;
    m_radius = std::isfinite(radius)
                   ? std::max(radius, 0.001f)
                   : 1.f;
}

CircleCollider::~CircleCollider()
{
}

void CircleCollider::Init(GameObject *owner)
{
    ColliderComponent::Init(owner);
}

void CircleCollider::OnUpdate()
{
}

void CircleCollider::Destroy()
{
    ColliderComponent::Destroy();
}

float CircleCollider::GetMomentOfInertia()
{
    return m_radius * m_radius / 2.f;
}

CollisionInfo *CircleCollider::GetColInfo()
{
    return new CircleColInfo(GetPos(), m_radius * m_owner->GetTransform()->GetScale().x);
}

CircleColInfo CircleCollider::GetWorldColInfo()
{
    const auto world = m_owner->GetTransform()->GetMatrix();
    const float xScale = std::hypot(world.m0, world.m1);
    return CircleColInfo(Vector2Transform(m_offset, world), m_radius * xScale);
}

CollisionManifold CircleCollider::IsColliding(ColliderComponent *other)
{
    return other->IsColliding(this);
}

CollisionManifold CircleCollider::IsColliding(CircleCollider *other)
{
    CircleColInfo otherInfo = other->GetWorldColInfo();
    CircleColInfo thisInfo = GetWorldColInfo();
    CollisionManifold colMani = ColCircleCircle(&otherInfo, &thisInfo);

    HandleCollisionState(colMani.penetration >= 0.f, other);
    return colMani;
}

CollisionManifold CircleCollider::IsColliding(RectCollider *other)
{
    std::unique_ptr<CollisionInfo> otherInfo(other->GetColInfo());
    std::unique_ptr<CollisionInfo> thisInfo(this->GetColInfo());

    CollisionManifold colMani = ColPolyCircle(
        dynamic_cast<PolyColInfo *>(otherInfo.get()),
        dynamic_cast<CircleColInfo *>(thisInfo.get()));

    colMani.normal = -colMani.normal;

    ColliderComponent::HandleCollisionState(colMani.penetration >= 0.f, other);

    return colMani;
}

void CircleCollider::DrawDebug()
{
    std::unique_ptr<CollisionInfo> colInfoPtr(GetColInfo());
    CircleColInfo *colInfo = static_cast<CircleColInfo *>(colInfoPtr.get());
    colInfo->pos.DrawCircle(colInfo->radius, m_debugColor);
}
