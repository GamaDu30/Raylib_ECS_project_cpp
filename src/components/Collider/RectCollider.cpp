#include "components/Collider/RectCollider.hpp"
#include "global/gameObject.hpp"
#include "components/TransformComponent.hpp"
#include "RectCollider.hpp"
#include "components/CameraComponent.hpp"
#include "components/Collider/CircleCollider.hpp"
#include "global/Scene.hpp"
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

    std::vector<raylib::Vector2> GetSupportPoints(
        const PolyColInfo *polygon,
        raylib::Vector2 direction)
    {
        std::vector<raylib::Vector2> result;

        float maxProjection = std::numeric_limits<float>::lowest();

        for (const auto &point : polygon->points)
        {
            float projection = point.DotProduct(direction);

            maxProjection = std::max(maxProjection, projection);
        }

        constexpr float epsilon = 0.001f;

        for (const auto &point : polygon->points)
        {
            float projection = point.DotProduct(direction);

            if (maxProjection - projection <= epsilon)
            {
                result.push_back(point);
            }
        }

        return result;
    }

    raylib::Vector2 ClosestPointOnSegment(
        raylib::Vector2 point,
        raylib::Vector2 a,
        raylib::Vector2 b)
    {
        raylib::Vector2 ab = b - a;
        raylib::Vector2 ap = point - a;

        float lengthSquared = ab.DotProduct(ab);

        if (lengthSquared <= 0.000001f)
            return a;

        float t = ap.DotProduct(ab) / lengthSquared;

        t = std::clamp(t, 0.f, 1.f);

        return a + ab * t;
    }

    raylib::Vector2 GetContactPoint(
        const PolyColInfo *polygon1,
        const PolyColInfo *polygon2,
        raylib::Vector2 normal)
    {
        auto support1 = GetSupportPoints(polygon1, normal);
        auto support2 = GetSupportPoints(polygon2, -normal);

        raylib::Vector2 contactPoint;

        // Sommet contre sommet
        if (support1.size() == 1 && support2.size() == 1)
        {
            contactPoint = (support1[0] + support2[0]) * 0.5f;
        }

        // Sommet contre face
        else if (support1.size() == 1)
        {
            raylib::Vector2 p = support1[0];

            raylib::Vector2 q = ClosestPointOnSegment(
                p, support2[0], support2[1]);

            contactPoint = (p + q) * 0.5f;
        }

        // Face contre sommet
        else if (support2.size() == 1)
        {
            raylib::Vector2 p = support2[0];

            raylib::Vector2 q = ClosestPointOnSegment(
                p, support1[0], support1[1]);

            contactPoint = (p + q) * 0.5f;
        }

        // Face contre face
        else
        {
            raylib::Vector2 tangent(-normal.y, normal.x);

            float a1 = tangent.DotProduct(support1[0]);
            float a2 = tangent.DotProduct(support1[1]);

            float b1 = tangent.DotProduct(support2[0]);
            float b2 = tangent.DotProduct(support2[1]);

            float start = std::max(
                std::min(a1, a2),
                std::min(b1, b2));

            float end = std::min(
                std::max(a1, a2),
                std::max(b1, b2));

            float tangentProjection = (start + end) * 0.5f;

            float normalProjection = (normal.DotProduct(support1[0]) +
                                      normal.DotProduct(support2[0])) *
                                     0.5f;

            contactPoint =
                normal * normalProjection +
                tangent * tangentProjection;
        }

        CameraComponent *cam = Scene::GetScene()->GetCam();

        contactPoint = Vector2Transform(
            contactPoint,
            MatrixInvert(cam ? cam->m_matrix : MatrixIdentity()));

        return contactPoint;
    }
}

RectCollider::RectCollider(raylib::Vector2 size, raylib::Vector2 offset)
{
    m_offset = offset;

    size.x = std::isfinite(size.x) ? std::max(size.x, 0.001f) : 1.f;
    size.y = std::isfinite(size.y) ? std::max(size.y, 0.001f) : 1.f;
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

float RectCollider::GetMomentOfInertia()
{
    raylib::Vector2 size = GetSize();
    return (size.x * size.x + size.y * size.y) / 12.f;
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

        CameraComponent *cam = Scene::GetScene()->GetCam();
        curPoint = Vector2Transform(curPoint, cam ? cam->m_matrix : MatrixIdentity());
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
    if (colMani.normal.DotProduct(centerDirection) > 0.0f)
    {
        colMani.normal = -colMani.normal;
    }

    if (colMani.penetration >= 0.0f)
    {
        colMani.contactPoint =
            GetContactPoint(thisPoly, otherPoly, colMani.normal);

        // DEBUG
        DrawCircle(colMani.contactPoint.x, colMani.contactPoint.y, 10, RED);
        DrawLine(
            colMani.contactPoint.x,
            colMani.contactPoint.y,
            colMani.contactPoint.x + colMani.normal.x * 100,
            colMani.contactPoint.y + colMani.normal.y * 100,
            GREEN);
    }

    ColliderComponent::HandleCollisionState(colMani.penetration >= 0.f, other);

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

raylib::Vector2 RectCollider::GetSize()
{
    return m_size;
}
