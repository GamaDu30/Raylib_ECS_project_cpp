#include "global/definitions.hpp"

#include "components/Collider/ColliderComponent.hpp"
#include "components/Collider/CircleCollider.hpp"
#include "components/Collider/RectCollider.hpp"
#include <array>
#include <cmath>

raylib::Vector2 GetAnchorOffset(Anchor anchor)
{
    switch (anchor)
    {
    case Anchor::TopLeft:
        return {0.0f, 0.0f};
    case Anchor::TopCenter:
        return {0.5f, 0.0f};
    case Anchor::TopRight:
        return {1.0f, 0.0f};
    case Anchor::CenterLeft:
        return {0.0f, 0.5f};
    case Anchor::Center:
        return {0.5f, 0.5f};
    case Anchor::CenterRight:
        return {1.0f, 0.5f};
    case Anchor::BottomLeft:
        return {0.0f, 1.0f};
    case Anchor::BottomCenter:
        return {0.5f, 1.0f};
    case Anchor::BottomRight:
        return {1.0f, 1.0f};
    }
    return {0.5f, 0.5f}; // fallback
}

raylib::Vector2 ToVec2(raylib::Vector3 vec3)
{
    return raylib::Vector2(vec3.x, vec3.y);
}

raylib::Vector3 ToVec3(raylib::Vector2 vec2)
{
    return raylib::Vector3(vec2.x, vec2.y, 0);
}

CollisionManifold ColCircleCircle(CircleColInfo *c1, CircleColInfo *c2)
{
    CollisionManifold manifold{};
    const raylib::Vector2 delta = c1->pos - c2->pos;
    const float distance = std::hypot(delta.x, delta.y);
    manifold.penetration = c1->radius + c2->radius - distance;
    if (manifold.penetration < 0.f)
    {
        return manifold;
    }

    // The solver pushes object1 along this normal and object2 against it.
    manifold.normal = distance > 0.f
                          ? raylib::Vector2(delta.x / distance, delta.y / distance)
                          : raylib::Vector2(1.f, 0.f);
    const raylib::Vector2 surface1 = c1->pos - manifold.normal * c1->radius;
    const raylib::Vector2 surface2 = c2->pos + manifold.normal * c2->radius;
    manifold.contactPoint = surface1 + (surface2 - surface1) * 0.5f;
    return manifold;
}

CollisionManifold ColPolyPoly(PolyColInfo *p1, PolyColInfo *p2)
{
    raylib::Vector2 rangeC1, rangeC2;
    std::array<PolyColInfo *, 2> shapes = {p1, p2};
    float curP;

    CollisionManifold colMani = CollisionManifold{.penetration = __FLT_MAX__};

    for (int y = 0; y < shapes.size(); y++)
    {
        for (int i = 0; i < shapes[y]->points.size(); i++)
        {
            rangeC1 = raylib::Vector2(__FLT_MAX__, -__FLT_MAX__);
            rangeC2 = rangeC1;

            raylib::Vector2 curVec = (shapes[y]->points[(i + 1) % shapes[y]->points.size()] - shapes[y]->points[i]).Normalize();
            raylib::Vector2 curNormal = raylib::Vector2(-curVec.y, curVec.x);

            for (raylib::Vector2 pointC1 : shapes[y]->points)
            {
                float dot = curNormal.DotProduct(pointC1);

                rangeC1.x = std::min(rangeC1.x, dot);
                rangeC1.y = std::max(rangeC1.y, dot);
            }

            for (raylib::Vector2 pointC2 : shapes[(y + 1) % 2]->points)
            {
                float dot = curNormal.DotProduct(pointC2);

                rangeC2.x = std::min(rangeC2.x, dot);
                rangeC2.y = std::max(rangeC2.y, dot);
            }

            if (rangeC1.y < rangeC2.x || rangeC2.y < rangeC1.x)
            {
                // Axis without overlapping so no collision
                colMani.penetration = -1.f;
                return colMani;
            }

            curP = std::min(rangeC1.y, rangeC2.y) - std::max(rangeC1.x, rangeC2.x);

            if (curP < colMani.penetration)
            {
                colMani.penetration = curP;
                colMani.normal = curNormal;
            }
        }
    }

    return colMani;
}

CollisionManifold ColPolyCircle(PolyColInfo *p, CircleColInfo *c)
{
    bool isInside = true;
    CollisionManifold colMani{};
    colMani.penetration = -1.f;

    for (int i = 0; i < p->points.size(); i++)
    {
        raylib::Vector2 curVec = (p->points[(i + 1) % p->points.size()] - p->points[i]);
        raylib::Vector2 curVecToPoint = c->pos - p->points[i];

        float t = std::clamp(curVecToPoint.DotProduct(curVec) / curVec.DotProduct(curVec), 0.0f, 1.0f);
        Vector2 projection = p->points[i] + curVec * t;

        if (c->pos.DistanceSqr(projection) < c->radius * c->radius || c->pos.DistanceSqr(p->points[i]) < c->radius * c->radius)
        {
            raylib::Vector2 delta = c->pos - projection;

            float distance = delta.Length();

            colMani.normal = delta.Normalize();
            colMani.penetration = c->radius - distance;
            colMani.contactPoint = projection;
        }

        // check with cross product if the point is on the right side of the edge
        if (curVec.x * curVecToPoint.y - curVec.y * curVecToPoint.x < 0)
        {
            isInside = false;
        }
    }

    return colMani;
}

bool shouldExit = false;
