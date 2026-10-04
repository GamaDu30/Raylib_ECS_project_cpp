#include "PhysicsSolver.hpp"
#include "components/RigidBodyComponent.hpp"
#include "global/gameObject.hpp"

namespace
{
float Cross(raylib::Vector2 a, raylib::Vector2 b)
{
    return a.x * b.y - a.y * b.x;
}

raylib::Vector2 GetVelocityAtPoint(
    raylib::Vector2 linearVelocity,
    float angularVelocity,
    raylib::Vector2 offset)
{
    return linearVelocity + raylib::Vector2(
                                -angularVelocity * offset.y,
                                angularVelocity * offset.x);
}
}

PhysicsSolver::PhysicsSolver()
{
}

PhysicsSolver::~PhysicsSolver()
{
}

void PhysicsSolver::ResolveCollision(CollisionManifold colMani)
{
    if (colMani.object1 == nullptr ||
        colMani.object2 == nullptr ||
        colMani.penetration < 0.0f)
    {
        return;
    }

    RigidBodyComponent *rb1 = colMani.object1->GetComponent<RigidBodyComponent>();
    RigidBodyComponent *rb2 = colMani.object2->GetComponent<RigidBodyComponent>();

    const float inverseMass1 = rb1 != nullptr && rb1->GetMass() > 0.0f
                                   ? 1.0f / rb1->GetMass()
                                   : 0.0f;
    const float inverseMass2 = rb2 != nullptr && rb2->GetMass() > 0.0f
                                   ? 1.0f / rb2->GetMass()
                                   : 0.0f;
    const float inverseMassSum = inverseMass1 + inverseMass2;

    if (inverseMassSum == 0.0f)
    {
        return;
    }

    const float inverseInertia1 =
        inverseMass1 > 0.0f && rb1->GetMomentOfInertia() > 0.0f
            ? 1.0f / rb1->GetMomentOfInertia()
            : 0.0f;
    const float inverseInertia2 =
        inverseMass2 > 0.0f && rb2->GetMomentOfInertia() > 0.0f
            ? 1.0f / rb2->GetMomentOfInertia()
            : 0.0f;

    const raylib::Vector2 normal = Vector2Normalize(colMani.normal);
    if (Vector2LengthSqr(normal) == 0.0f)
    {
        return;
    }

    const raylib::Vector3 position1 = colMani.object1->GetTransform()->GetPos();
    const raylib::Vector3 position2 = colMani.object2->GetTransform()->GetPos();
    const raylib::Vector2 offset1 =
        colMani.contactPoint - raylib::Vector2(position1.x, position1.y);
    const raylib::Vector2 offset2 =
        colMani.contactPoint - raylib::Vector2(position2.x, position2.y);

    const raylib::Vector2 velocity1 = rb1 != nullptr ? rb1->GetVelocity() : raylib::Vector2::Zero();
    const raylib::Vector2 velocity2 = rb2 != nullptr ? rb2->GetVelocity() : raylib::Vector2::Zero();
    const float angularVelocity1 = rb1 != nullptr ? rb1->GetAngularVelocity() : 0.0f;
    const float angularVelocity2 = rb2 != nullptr ? rb2->GetAngularVelocity() : 0.0f;
    const raylib::Vector2 relativeVelocity =
        GetVelocityAtPoint(velocity1, angularVelocity1, offset1) -
        GetVelocityAtPoint(velocity2, angularVelocity2, offset2);

    const float velocityAlongNormal =
        Vector2DotProduct(relativeVelocity, normal);

    if (velocityAlongNormal >= 0.0f)
    {
        return;
    }

    const float restitution = (rb1 != nullptr ? rb1->GetRestitution() : 0 + rb2 != nullptr ? rb2->GetRestitution()
                                                                                           : 0) *
                              0.5f;

    const float angularEffect1 = Cross(offset1, normal);
    const float angularEffect2 = Cross(offset2, normal);
    const float impulseMagnitude =
        -(1.0f + restitution) * velocityAlongNormal /
        (inverseMassSum +
         angularEffect1 * angularEffect1 * inverseInertia1 +
         angularEffect2 * angularEffect2 * inverseInertia2);
    const raylib::Vector2 impulse = normal * impulseMagnitude;

    if (rb1 != nullptr)
    {
        rb1->SetVelocity(velocity1 + impulse * inverseMass1);
        rb1->SetAngularVelocity(
            angularVelocity1 + Cross(offset1, impulse) * inverseInertia1);
    }

    if (rb2 != nullptr)
    {
        rb2->SetVelocity(velocity2 - impulse * inverseMass2);
        rb2->SetAngularVelocity(
            angularVelocity2 - Cross(offset2, impulse) * inverseInertia2);
    }
}

void PhysicsSolver::CorrectPosition(CollisionManifold colMani)
{
    if (colMani.object1 == nullptr ||
        colMani.object2 == nullptr ||
        colMani.penetration <= 0.0f)
    {
        return;
    }

    RigidBodyComponent *rb1 = colMani.object1->GetComponent<RigidBodyComponent>();
    RigidBodyComponent *rb2 = colMani.object2->GetComponent<RigidBodyComponent>();

    const float inverseMass1 = rb1 != nullptr && rb1->GetMass() > 0.0f
                                   ? 1.0f / rb1->GetMass()
                                   : 0.0f;
    const float inverseMass2 = rb2 != nullptr && rb2->GetMass() > 0.0f
                                   ? 1.0f / rb2->GetMass()
                                   : 0.0f;
    const float inverseMassSum = inverseMass1 + inverseMass2;

    if (inverseMassSum == 0.0f)
    {
        return;
    }

    constexpr float penetrationSlop = 0.01f;
    constexpr float correctionPercent = 0.8f;

    const float correctionMagnitude =
        std::max(colMani.penetration - penetrationSlop, 0.0f) /
        inverseMassSum * correctionPercent;
    const raylib::Vector2 correction = colMani.normal * correctionMagnitude;

    if (inverseMass1 > 0.0f)
    {
        raylib::Vector3 &position1 = colMani.object1->GetTransform()->GetPos();
        position1 += raylib::Vector3(
            correction.x * inverseMass1,
            correction.y * inverseMass1,
            0.0f);
    }

    if (inverseMass2 > 0.0f)
    {
        raylib::Vector3 &position2 = colMani.object2->GetTransform()->GetPos();
        position2 -= raylib::Vector3(
            correction.x * inverseMass2,
            correction.y * inverseMass2,
            0.0f);
    }
}
