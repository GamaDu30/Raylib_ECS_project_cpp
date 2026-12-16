#pragma once

#include "components/Component.hpp"

class RectTransformComponent : public Component<RectTransformComponent>
{
    // Anchor values are normalized (0 to 1) and represent the percentage of the parent rectangle's size
    raylib::Vector2 m_anchorMin = raylib::Vector2(0, 0);
    raylib::Vector2 m_anchorMax = raylib::Vector2(1, 1);

    raylib::Vector2 m_size = raylib::Vector2(0, 0);
    raylib::Vector2 m_pivot = raylib::Vector2(0.5f, 0.5f);

public:
    void Init(GameObject *owner) override;
    void OnUpdate() override;

    raylib::Vector2 &GetAnchorMin();
    raylib::Vector2 &GetAnchorMax();

    void SetAnchors(float anchorMinX, float anchorMinY, float anchorMaxX, float anchorMaxY);

    void SetSize(raylib::Vector2 size = raylib::Vector2(100, 100));
    void SetPivot(raylib::Vector2 pivot = raylib::Vector2(0.5f, 0.5f));

    raylib::Rectangle GetWorldRectangle();

    void DebugRender();
};
