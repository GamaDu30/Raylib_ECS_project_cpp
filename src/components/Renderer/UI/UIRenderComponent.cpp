#include "components/Renderer/UI/UIRenderComponent.hpp"
#include "components/RectTransformComponent.hpp"
#include "global/gameObject.hpp"
#include "UIRenderComponent.hpp"

UIRenderComponent::UIRenderComponent()
{
}

UIRenderComponent::~UIRenderComponent()
{
}

void UIRenderComponent::Init(GameObject *owner)
{
    RenderComponentBase::Init(owner);

    owner->EnsureRectTransform();
}

void UIRenderComponent::OnUpdate()
{
}

void UIRenderComponent::Destroy()
{
    Component::Destroy();
}

void UIRenderComponent::OnRender()
{
}

raylib::Rectangle UIRenderComponent::GetCollision()
{
    if (auto *rect = m_owner->GetRectTransform())
    {
        return rect->GetWorldRectangle();
    }

    return raylib::Rectangle(0, 0, 0, 0);
}
