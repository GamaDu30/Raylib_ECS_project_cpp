#include "components/RectTransformComponent.hpp"
#include "components/Component.hpp"
#include "components/Renderer/UI/CanvasComponent.hpp"
#include "global/gameObject.hpp"

void RectTransformComponent::Init(GameObject *owner)
{
    Component::Init(owner);
    // A whole subtree can be attached to a canvas after construction.
    for (auto *child : owner->GetTransform()->GetChildren())
        child->GetOwner()->EnsureRectTransform();
}

void RectTransformComponent::OnUpdate()
{
    if (m_anchorMin.GetX() > m_anchorMax.GetX())
    {
        float tempX = m_anchorMin.GetX();
        m_anchorMin.SetX(m_anchorMax.GetX());
        m_anchorMax.SetX(tempX);
    }

    if (m_anchorMin.GetY() > m_anchorMax.GetY())
    {
        float tempY = m_anchorMin.GetY();
        m_anchorMin.SetY(m_anchorMax.GetY());
        m_anchorMax.SetY(tempY);
    }
}

raylib::Vector2 &RectTransformComponent::GetAnchorMin()
{
    return m_anchorMin;
}

raylib::Vector2 &RectTransformComponent::GetAnchorMax()
{
    return m_anchorMax;
}

void RectTransformComponent::SetAnchors(float anchorMinX, float anchorMinY, float anchorMaxX, float anchorMaxY)
{
    m_anchorMin.SetX(anchorMinX);
    m_anchorMin.SetY(anchorMinY);
    m_anchorMax.SetX(anchorMaxX);
    m_anchorMax.SetY(anchorMaxY);
}

void RectTransformComponent::SetSize(raylib::Vector2 size)
{
    m_size = size;
}

void RectTransformComponent::SetPivot(raylib::Vector2 pivot)
{
    m_pivot = pivot;
}

raylib::Rectangle RectTransformComponent::GetWorldRectangle()
{
    raylib::Rectangle border;
    CanvasComponent *canvas = m_owner->GetComponent<CanvasComponent>();

    if (canvas)
    {
        border = canvas->GetBorder();
    }
    else
    {
        auto *parent = m_owner->GetTransform()->GetParent();
        auto *parentRect = parent ? parent->GetOwner()->GetRectTransform() : nullptr;
        if (!parentRect)
            return {};

        border = parentRect->GetWorldRectangle();
        if (border.width <= 0 || border.height <= 0)
            return {};
    }

    raylib::Rectangle finalRect = raylib::Rectangle();

    if (m_anchorMin.GetX() == m_anchorMax.GetX())
    {
        finalRect.SetX(border.GetX() + border.GetWidth() * m_anchorMin.x - m_size.x * 0.5f);
        finalRect.SetWidth(m_size.x);
    }
    else
    {
        finalRect.SetX(border.GetX() + border.GetWidth() * m_anchorMin.x);
        finalRect.SetWidth(border.GetWidth() * (m_anchorMax.x - m_anchorMin.x));
    }

    // Same for Y axis
    if (m_anchorMin.GetY() == m_anchorMax.GetY())
    {
        finalRect.SetY(border.GetY() + border.GetHeight() * m_anchorMin.y - m_size.y * 0.5f);
        finalRect.SetHeight(m_size.y);
    }
    else
    {
        finalRect.SetY(border.GetY() + border.GetHeight() * m_anchorMin.y);
        finalRect.SetHeight(border.GetHeight() * (m_anchorMax.y - m_anchorMin.y));
    }

    return finalRect;
}

void RectTransformComponent::DebugRender()
{
    raylib::Rectangle worldRect = GetWorldRectangle();
    if (worldRect.width <= 0 || worldRect.height <= 0)
        return;

    worldRect.DrawLines(WHITE, 1);
    DrawText(m_owner->GetName().c_str(), worldRect.GetX() + 8, worldRect.GetY() + 8, 15, WHITE);
}
