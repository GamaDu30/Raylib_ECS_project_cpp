#pragma once

#include "global/definitions.hpp"
#include "components/Renderer/RenderComponentBase.hpp"

class UIRenderComponent : public RenderComponentBase
{
public:
    UIRenderComponent();
    ~UIRenderComponent();

    virtual void Init(GameObject *owner);
    virtual void OnUpdate();
    virtual void Destroy();

    virtual void OnRender();

    raylib::Rectangle GetCollision();
};
