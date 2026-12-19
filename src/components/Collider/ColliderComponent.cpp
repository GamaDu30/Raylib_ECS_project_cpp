#include "components/Collider/ColliderComponent.hpp"
#include "algorithm"
#include <chrono>
#include "global/gameObject.hpp"
#include "components/TransformComponent.hpp"
#include "components/CameraComponent.hpp"
#include "global/Scene.hpp"

void ColliderComponent::ClearCollision()
{
    std::vector<ColliderComponent *> colliderList = Component::GetInstancesAssignable<ColliderComponent>();

    for (unsigned int uid : m_collidersCompId)
    {
        auto it = std::find_if(colliderList.begin(), colliderList.end(),
                               [uid](ColliderComponent *collider)
                               {
                                   return collider->m_uid == uid;
                               });

        if (it != colliderList.end())
        {
            ColliderComponent *other = *it;

            other->RemoveColliderUID(m_uid);
            other->m_owner->OnCollisionExit(this);
        }
    }

    m_collidersCompId.clear();
}

ColliderComponent::ColliderComponent()
{
    m_collidersCompId = std::vector<unsigned int>();
    m_debugColor = raylib::Color(255, 0, 0, 95);
}

ColliderComponent::~ColliderComponent()
{
    ClearCollision();
}

void ColliderComponent::Init(GameObject *owner)
{
    Component::Init(owner);
}

void ColliderComponent::OnUpdate()
{
}

void ColliderComponent::Destroy()
{
    Component::Destroy();
}

std::vector<CollisionManifold> ColliderComponent::GetAllCollisions()
{
    std::vector<CollisionManifold> colManifolds = {};
    auto colliders = ComponentBase::GetInstancesAssignable<ColliderComponent>();

    for (size_t i = 0; i < colliders.size(); i++)
    {
        for (size_t j = i + 1; j < colliders.size(); j++)
        {
            if (!colliders[i]->GetOwner()->IsInit() || !colliders[j]->GetOwner()->IsInit() || colliders[i]->GetOwner() == colliders[j]->GetOwner() || !colliders[i]->GetActive() || !colliders[j]->GetActive())
                continue;

            CollisionManifold colMani = colliders[i]->IsColliding(colliders[j]);
            colMani.object1 = colliders[i]->m_owner;
            colMani.object2 = colliders[j]->m_owner;
            colManifolds.push_back(colMani);
        }
    }

    return colManifolds;
}

void ColliderComponent::SetActive(bool active)
{
    Component::SetActive(active);

    if (!active)
    {
        ClearCollision();
    }
}

raylib::Vector2 ColliderComponent::GetPos()
{
    raylib::Vector2 pos = raylib::Vector2(
        m_owner->GetTransform()->GetPos().x + m_offset.x * 2,
        m_owner->GetTransform()->GetPos().y + m_offset.y * 2);

    CameraComponent *cam = Scene::GetScene()->GetCam();

    return Vector2Transform(pos, cam ? cam->m_matrix : MatrixIdentity());
}

void ColliderComponent::HandleCollisionState(bool curColState, ColliderComponent *other)
{
    // Check if Collider UID is already in vector (this means they're already colliding)
    bool isCurrentlyColliding = std::find(m_collidersCompId.begin(), m_collidersCompId.end(), other->m_uid) != m_collidersCompId.end();

    if (!isCurrentlyColliding && curColState)
    {
        m_collidersCompId.push_back(other->m_uid);
        other->m_collidersCompId.push_back(m_uid);

        this->m_owner->OnCollisionEnter(other);
        other->m_owner->OnCollisionEnter(this);

        m_debugColor = raylib::Color(0, 255, 0, 95);
    }
    else if (isCurrentlyColliding && !curColState)
    {
        RemoveColliderUID(other->m_uid);
        other->RemoveColliderUID(m_uid);

        this->m_owner->OnCollisionExit(other);
        other->m_owner->OnCollisionExit(this);

        m_debugColor = raylib::Color(255, 0, 0, 95);
    }
}

void ColliderComponent::RemoveColliderUID(size_t uid)
{
    auto id = std::find(m_collidersCompId.begin(), m_collidersCompId.end(), uid);

    if (id != m_collidersCompId.end())
    {
        m_collidersCompId.erase(id);
    }
}
