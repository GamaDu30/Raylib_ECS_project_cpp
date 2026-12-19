#include "components/CameraComponent.hpp"
#include "global/gameObject.hpp"
#include "components/TransformComponent.hpp"
#include "global/Scene.hpp"

CameraComponent::CameraComponent(Color bgColor)
{
    m_zoom = 1;
    m_lastZoom = m_zoom;
    m_rotation = 0.f;
    m_lastRotation = m_rotation;

    m_bgColor = bgColor;

    m_matrix = MatrixIdentity();

    if (Scene::GetScene()->GetCam() == nullptr)
    {
        Scene::GetScene()->SetCam(this);
    }
}

CameraComponent::~CameraComponent()
{
    Scene::GetScene()->ClearCam(m_uid);
}

void CameraComponent::UpdateMatrix()
{
    raylib::Vector3 ownerPos = m_owner->GetTransform()->GetPos();

    m_matrix = MatrixMultiply(MatrixMultiply(
                                  MatrixScale(m_zoom, m_zoom, 1), MatrixRotateZ(m_rotation)),
                              MatrixTranslate(-ownerPos.x + SCREEN_W * 0.5f, -ownerPos.y + SCREEN_H * 0.5f, 0));
}

void CameraComponent::Init(GameObject *owner)
{
    Component::Init(owner);
    UpdateMatrix();
}

void CameraComponent::OnUpdate()
{
    raylib::Vector3 ownerPos = m_owner->GetTransform()->GetPos();

    if (m_lastPos != ownerPos || m_lastZoom != m_zoom || m_lastRotation != m_rotation)
    {
        m_lastPos = ownerPos;
        m_lastZoom = m_zoom;
        m_lastRotation = m_rotation;

        m_isDirty = true;
    }

    if (m_isDirty)
    {
        UpdateMatrix();

        m_isDirty = false;
    }
}

void CameraComponent::Destroy()
{
    Component::Destroy();
}

void CameraComponent::PushMatrix()
{
    rlPushMatrix();

    if (m_target == nullptr)
    {
        rlMultMatrixf(this->m_matrix.ToFloatV().v);
    }
    else
    {
        rlTranslatef(-m_target->GetPos().x + SCREEN_W * 0.5f, -m_target->GetPos().y + SCREEN_H * 0.5f, 0);
    }

    ClearBackground(this->m_bgColor);
}
raylib::Vector2 CameraComponent::GetMousePos()
{
    raylib::Vector2 mousePos = GetMousePosition();
    mousePos.x += m_owner->GetTransform()->GetPos().x - SCREEN_W * 0.5f;
    mousePos.y += m_owner->GetTransform()->GetPos().y - SCREEN_H * 0.5f;
    return mousePos;
}

void CameraComponent::SetTarget(TransformComponent *target)
{
    m_target = target;
}

void CameraComponent::ClearTarget(size_t uid)
{
    if (m_target != nullptr && m_target->GetOwner() != nullptr && m_target->GetOwner()->GetUID() == uid)
    {
        m_target = nullptr;
    }
}
