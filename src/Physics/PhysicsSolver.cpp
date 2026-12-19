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

    if (!rb1->GetActive())
        rb1 = nullptr;

    if (!rb2->GetActive())
        rb2 = nullptr;

    raylib::Vector2 velocity1 = (rb1 != nullptr) ? rb1->GetVelocity() : 0.f;
    raylib::Vector2 velocity2 = (rb2 != nullptr) ? rb2->GetVelocity() : 0.f;

    float inertia1 = (rb1 != nullptr) ? rb1->GetMomentOfInertia() : 0.f;
    float inertia2 = (rb2 != nullptr) ? rb2->GetMomentOfInertia() : 0.f;

    float invInertia1 = inertia1 > 0.f ? 1.f / inertia1 : 0.f;
    float invInertia2 = inertia2 > 0.f ? 1.f / inertia2 : 0.f;

    float angularVelocity1 = (rb1 != nullptr) ? rb1->GetAngularVelocity() : 0.f;
    float angularVelocity2 = (rb2 != nullptr) ? rb2->GetAngularVelocity() : 0.f;

    raylib::Vector2 vecCenterToContact1 = colMani.contactPoint - ToVec2(colMani.object1->GetTransform()->GetPos());
    raylib::Vector2 vecCenterToContact2 = colMani.contactPoint - ToVec2(colMani.object2->GetTransform()->GetPos());

    raylib::Vector2 contactVelocity1 = GetVelocityAtPoint(velocity1, angularVelocity1, vecCenterToContact1);
    raylib::Vector2 contactVelocity2 = GetVelocityAtPoint(velocity2, angularVelocity2, vecCenterToContact2);

    float velocityAlongNormal = Vector2DotProduct(contactVelocity1 - contactVelocity2, colMani.normal);

    // If objects gettin farther away no need to go further
    if (velocityAlongNormal > 0)
    {
        return;
    }

    float mass1 = rb1 != nullptr ? rb1->GetMass() : 1.f;
    float mass2 = rb2 != nullptr ? rb2->GetMass() : 1.f;

    float invMass1 = rb1 != nullptr ? (1.f / mass1) : 0;
    float invMass2 = rb2 != nullptr ? (1.f / mass2) : 0;

    float restitution1 = rb1 != nullptr ? rb1->GetRestitution() : 0.f;
    float restitution2 = rb2 != nullptr ? rb2->GetRestitution() : 0.f;

    float e;

    if (rb1 != nullptr && rb2 != nullptr)
    {
        e = (restitution1 + restitution2) * 0.5f;
    }
    else
    {
        e = rb1 != nullptr ? rb1->GetRestitution() : (rb2 != nullptr ? rb2->GetRestitution() : 0.f);
    }

    float r1CrossN = Cross(vecCenterToContact1, colMani.normal);
    float r2CrossN = Cross(vecCenterToContact2, colMani.normal);

    float angularTerm1 = r1CrossN * r1CrossN * invInertia1;
    float angularTerm2 = r2CrossN * r2CrossN * invInertia2;

    float denominator = invMass1 + invMass2 + angularTerm1 + angularTerm2;

    if (denominator <= 0.f)
        return;

    float j = (1.f + e) * velocityAlongNormal / denominator;

    raylib::Vector2 impulse = colMani.normal * j;

    if (rb1 != nullptr)
    {
        rb1->SetVelocity(velocity1 - impulse * invMass1);
        rb1->SetAngularVelocity(angularVelocity1 - Cross(vecCenterToContact1, impulse) * invInertia1);
    }

    if (rb2 != nullptr)
    {
        rb2->SetVelocity(velocity2 + impulse * invMass2);
        rb2->SetAngularVelocity(angularVelocity2 + Cross(vecCenterToContact2, impulse) * invInertia2);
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
