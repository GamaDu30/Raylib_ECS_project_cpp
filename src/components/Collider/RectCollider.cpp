#include "components/Collider/RectCollider.hpp"
#include "global/gameObject.hpp"
#include "components/TransformComponent.hpp"
#include "RectCollider.hpp"
#include "components/CameraComponent.hpp"
#include "components/Collider/CircleCollider.hpp"
#include <memory>
#include <limits>

namespace
{
raylib::Vector2 GetPolygonCenter(const PolyColInfo *polygon)
{
    raylib::Vector2 center = raylib::Vector2::Zero();
    for (const raylib::Vector2 &point : polygon->points)
    {
        center += point;
    }
    return center / static_cast<float>(polygon->points.size());
}

raylib::Vector2 GetContactPoint(
    const PolyColInfo *polygon1,
    const PolyColInfo *polygon2,
    raylib::Vector2 normal)
{
    const raylib::Vector2 tangent(-normal.y, normal.x);
    float minNormal1 = std::numeric_limits<float>::max();
    float maxNormal2 = -std::numeric_limits<float>::max();
    float minTangent1 = std::numeric_limits<float>::max();
    float maxTangent1 = -std::numeric_limits<float>::max();
    float minTangent2 = std::numeric_limits<float>::max();
    float maxTangent2 = -std::numeric_limits<float>::max();

    for (const raylib::Vector2 &point : polygon1->points)
    {
        const float normalProjection = normal.DotProduct(point);
        const float tangentProjection = tangent.DotProduct(point);
        minNormal1 = std::min(minNormal1, normalProjection);
        minTangent1 = std::min(minTangent1, tangentProjection);
        maxTangent1 = std::max(maxTangent1, tangentProjection);
    }

    for (const raylib::Vector2 &point : polygon2->points)
    {
        const float normalProjection = normal.DotProduct(point);
        const float tangentProjection = tangent.DotProduct(point);
        maxNormal2 = std::max(maxNormal2, normalProjection);
        minTangent2 = std::min(minTangent2, tangentProjection);
        maxTangent2 = std::max(maxTangent2, tangentProjection);
    }

    const float tangentStart = std::max(minTangent1, minTangent2);
    const float tangentEnd = std::min(maxTangent1, maxTangent2);
    const float normalProjection = (minNormal1 + maxNormal2) * 0.5f;
    const float tangentProjection = (tangentStart + tangentEnd) * 0.5f;
    raylib::Vector2 contactPoint =
        normal * normalProjection + tangent * tangentProjection;

    if (CameraComponent::GetMainCam() != nullptr)
    {
        contactPoint = Vector2Transform(
            contactPoint,
            MatrixInvert(CameraComponent::GetMainCam()->m_matrix));
    }

    return contactPoint;
}
}

RectCollider::RectCollider(raylib::Vector2 size, raylib::Vector2 offset)
{
    m_offset = offset;
    m_size = size;
}

RectCollider::~RectCollider()
{
}

void RectCollider::Init(GameObject *owner)
{
    ColliderComponent::Init(owner);
}

void RectCollider::OnUpdate()
{
    ColliderComponent::OnUpdate();
}

void RectCollider::Destroy()
{
    ColliderComponent::Destroy();
}

CollisionInfo *RectCollider::GetColInfo()
{
    std::vector<raylib::Vector2> localPoints = {
        raylib::Vector2(),
        raylib::Vector2(m_size.x, 0),
        m_size,
        raylib::Vector2(0, m_size.y)};

    for (raylib::Vector2 &curPoint : localPoints)
    {
        curPoint -= m_size * 0.5f;
        curPoint = Vector2Transform(curPoint, m_owner->GetTransform()->GetMatrix());

        if (CameraComponent::GetMainCam() != nullptr)
        {
            curPoint = Vector2Transform(curPoint, CameraComponent::GetMainCam()->m_matrix);
        }
    }

    return new PolyColInfo(localPoints);
}

CollisionManifold RectCollider::IsColliding(ColliderComponent *other)
{
    return other->IsColliding(this);
}

CollisionManifold RectCollider::IsColliding(RectCollider *other)
{
    std::unique_ptr<CollisionInfo> thisInfo(GetColInfo());
    std::unique_ptr<CollisionInfo> otherInfo(other->GetColInfo());
    CollisionManifold colMani = ColPolyPoly(
        dynamic_cast<PolyColInfo *>(thisInfo.get()),
        dynamic_cast<PolyColInfo *>(otherInfo.get()));

    PolyColInfo *thisPoly = dynamic_cast<PolyColInfo *>(thisInfo.get());
    PolyColInfo *otherPoly = dynamic_cast<PolyColInfo *>(otherInfo.get());
    const raylib::Vector2 centerDirection =
        GetPolygonCenter(thisPoly) - GetPolygonCenter(otherPoly);
    if (colMani.normal.DotProduct(centerDirection) < 0.0f)
    {
        colMani.normal = -colMani.normal;
    }

    if (colMani.penetration >= 0.0f)
    {
        colMani.contactPoint =
            GetContactPoint(thisPoly, otherPoly, colMani.normal);
    }

    ColliderComponent::HandleCollisionState(colMani.penetration >= 0.f, other);

    // DEBUG
    DrawText(std::to_string(colMani.penetration).c_str(), GetPos().x, GetPos().y - 300, 20, WHITE);
    DrawCircle(colMani.contactPoint.x, colMani.contactPoint.y, 10, RED);
    DrawLine(
        colMani.contactPoint.x,
        colMani.contactPoint.y,
        colMani.contactPoint.x + colMani.normal.x * 100,
        colMani.contactPoint.y + colMani.normal.y * 100,
        GREEN);
    //

    return colMani;
}

CollisionManifold RectCollider::IsColliding(CircleCollider *other)
{
    std::unique_ptr<CollisionInfo> thisInfo(this->GetColInfo());
    std::unique_ptr<CollisionInfo> otherInfo(other->GetColInfo());

    CollisionManifold colMani = ColPolyCircle(
        dynamic_cast<PolyColInfo *>(thisInfo.get()),
        dynamic_cast<CircleColInfo *>(otherInfo.get()));

    ColliderComponent::HandleCollisionState(colMani.penetration >= 0.f, other);

    return colMani;
}

void RectCollider::DrawDebug()
{
    std::unique_ptr<CollisionInfo> colInfoPtr(GetColInfo());
    PolyColInfo *colInfo = static_cast<PolyColInfo *>(colInfoPtr.get());

    for (int i = 0; i < colInfo->points.size(); i++)
    {
        colInfo->points[i].DrawLine(colInfo->points[(i + 1) % colInfo->points.size()], 2.5f, m_debugColor);
    }
}