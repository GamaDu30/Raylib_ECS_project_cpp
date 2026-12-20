#include "RigidBodyComponent.hpp"
#include "global/gameObject.hpp"

#include "components/Collider/RectCollider.hpp"

RigidBodyComponent::RigidBodyComponent()
{
}

RigidBodyComponent::~RigidBodyComponent()
{
}

void RigidBodyComponent::Init(GameObject *owner)
{
    Component::Init(owner);
    m_transform = owner->GetTransform();
    UseGravity(true);

    RecalculateInertia();
}

void RigidBodyComponent::OnUpdate()
{
}

void RigidBodyComponent::OnFixedUpdate()
{
    if (m_transform == nullptr)
    {
        return;
    }
}

void RigidBodyComponent::Destroy()
{
    Component::Destroy();
}

void RigidBodyComponent::OnComponentAdded(ComponentBase *component)
{
    if (dynamic_cast<ColliderComponent *>(component))
    {
        RecalculateInertia();
    }
}

void RigidBodyComponent::IntegrateForces()
{
    if (m_isStatic)
    {
        return;
    }

    float deltaTime = 1.f / FIXED_UPDATE_FREQUENCY;

    m_velocity += m_acceleration * deltaTime;

    if (m_momentOfInertia > 0.0f)
    {
        float angularAcceleration =
            m_torque / m_momentOfInertia;

        m_angularVelocity +=
            angularAcceleration * deltaTime;
    }

    m_angularVelocity *=
        1.0f / (1.0f + m_angularDrag * deltaTime);

    m_torque = 0.0f;
}

void RigidBodyComponent::ApplyForces()
{
    if (m_isStatic)
    {
        return;
    }

    float deltaTime = 1.f / FIXED_UPDATE_FREQUENCY;

    m_transform->GetPos() += raylib::Vector3(
                                 m_velocity.x,
                                 m_velocity.y,
                                 0.0f) *
                             deltaTime;

    m_transform->GetRotation() += m_angularVelocity * deltaTime;
}

void RigidBodyComponent::AddForce(raylib::Vector2 forceToAdd)
{
    m_velocity += forceToAdd;
}

void RigidBodyComponent::UseGravity(bool useGravity)
{
    m_hasGravity = useGravity;
    m_acceleration.y = m_hasGravity ? GRAVITY_FORCE : 0.f;
}

void RigidBodyComponent::SetVelocity(raylib::Vector2 velocity)
{
    m_velocity = velocity;
}

raylib::Vector2 RigidBodyComponent::GetVelocity()
{
    return m_velocity;
}

void RigidBodyComponent::SetAngularVelocity(float value)
{
    m_angularVelocity = value;
}

float RigidBodyComponent::GetAngularVelocity()
{
    return m_angularVelocity;
}

void RigidBodyComponent::SetMass(float value)
{
    if (!std::isfinite(value))
        return;

    m_mass = std::max(value, 0.001f);

    if (m_owner)
        RecalculateInertia();
}

float RigidBodyComponent::GetMass()
{
    return m_mass;
}

float RigidBodyComponent::GetInverseMass()
{
    return m_isStatic ? 0.f : 1.f / m_mass;
}

void RigidBodyComponent::SetRestitution(float value)
{
    if (!std::isfinite(value))
        return;

    m_restitution = std::clamp(value, 0.f, 1.f);
}

float RigidBodyComponent::GetRestitution()
{
    return m_restitution;
}

void RigidBodyComponent::AddTorque(float torque)
{
    m_torque += torque;
}

void RigidBodyComponent::RecalculateInertia()
{
    auto *collider =
        m_owner->GetComponent<ColliderComponent>();

    m_momentOfInertia = collider
                            ? collider->GetMomentOfInertia() * m_mass
                            : 0.0f;
}

void RigidBodyComponent::OnComponentRemoved(ComponentBase *component)
{
    if (dynamic_cast<ColliderComponent *>(component))
    {
        RecalculateInertia();
    }
}

void RigidBodyComponent::SetMomentOfInertia(float value)
{
    if (!std::isfinite(value))
        return;

    m_momentOfInertia = std::max(value, 0.f);
}

float RigidBodyComponent::GetMomentOfInertia()
{
    return m_momentOfInertia;
}

float RigidBodyComponent::GetInverseInertia()
{
    return m_isStatic || m_momentOfInertia <= 0.f
               ? 0.f
               : 1.f / m_momentOfInertia;
}

void RigidBodyComponent::SetStatic(bool value)
{
    m_isStatic = value;

    if (m_isStatic)
    {
        m_velocity = raylib::Vector2::Zero();
        m_angularVelocity = 0.f;
    }
}

bool RigidBodyComponent::IsStatic()
{
    return m_isStatic;
}
