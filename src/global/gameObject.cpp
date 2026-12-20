#include "global/gameObject.hpp"
#include "algorithm"
#include "components/ComponentBase.hpp"
#include "components/TransformComponent.hpp"
#include "components/Renderer/RenderComponent.hpp"
#include "components/Collider/ColliderComponent.hpp"
#include "components/Renderer/RectRenderer.hpp"
#include "components/CameraComponent.hpp"
#include "global/Scene.hpp"

unsigned int GameObject::m_curUID = 0;
std::vector<GameObject *> GameObject::m_persistentObjects = {};

GameObject::GameObject(std::string name)
{
    m_name = name;
    m_uid = m_curUID;

    if (m_name == "")
    {
        m_name = "GameObject " + std::to_string(m_curUID);
    }

    m_curUID++;

    AddComponentInternal<TransformComponent>();
}

GameObject::~GameObject()
{
    if (Scene::GetScene() != nullptr)
        if (Scene::GetScene()->GetCam() != nullptr)
            Scene::GetScene()->GetCam()->ClearTarget(m_uid);

    for (int i = m_components.size() - 1; i >= 0; i--)
    {
        delete m_components[i];
    }

    m_components.clear();
}

void GameObject::CheckDestroyComponent()
{
    for (int i = m_components.size() - 1; i >= 0; i--)
    {
        ComponentBase *comp = m_components[i];

        if (comp == m_transformComp || !comp->GetIsDestroyed())
        {
            continue;
        }

        m_components.erase(m_components.begin() + i);

        for (ComponentBase *component : m_components)
        {
            component->OnComponentRemoved(comp);
        }

        delete comp;
    }
}

std::string GameObject::GetName()
{
    return m_name;
}

TransformComponent *GameObject::GetTransform()
{
    return m_transformComp;
}

RectTransformComponent *GameObject::EnsureRectTransform()
{
    if (auto *rect = GetRectTransform())
        return rect;

    return AddComponent<RectTransformComponent>();
}

void GameObject::OnCollisionEnter(ColliderComponent *collider)
{
}

void GameObject::OnCollisionExit(ColliderComponent *collider)
{
}

void GameObject::SetActive(bool active)
{
    if (m_isDestroyed && active)
    {
        TraceLog(LOG_WARNING, "You tried to set a destroyed gameobject to active");
        return;
    }

    m_isActive = active;

    for (ComponentBase *component : m_components)
    {
        component->SetActive(active);
    }

    for (TransformComponent *child : GetTransform()->GetChildren())
    {
        child->GetOwner()->SetActive(active);
    }
}

void GameObject::Destroy()
{
    if (m_isDestroyed)
        return;

    m_isDestroyed = true;

    m_events.DisconnectAll();

    for (TransformComponent *child : GetTransform()->GetChildren())
    {
        child->GetOwner()->Destroy();
    }

    SetActive(false);
}

bool GameObject::IsInit()
{
    return m_isInit;
}

void GameObject::RegisterEvent(std::function<void()> unregisterMethod)
{
    m_events.Add(unregisterMethod);
}

void GameObject::DestroyPersistentObjects()
{
    for (GameObject *go : m_persistentObjects)
    {
        delete go;
    }

    m_persistentObjects.clear();
}

size_t GameObject::GetUID()
{
    return m_uid;
}

void GameObject::Start()
{
    m_isInit = true;
}

void GameObject::OnUpdate()
{
}

void GameObject::OnFixedUpdate()
{
}

void GameObject::OnLateUpdate()
{
}

void GameObject::DontDestroyOnLoad()
{
    m_persistentObjects.push_back(this);
}

void GameObject::Update()
{
    if (!m_isActive)
    {
        return;
    }

    // Parenting under a canvas can append a RectTransform during this pass.
    for (size_t i = 0; i < m_components.size(); ++i)
    {
        m_components[i]->Update();
    }

    OnUpdate();
}

void GameObject::FixedUpdate()
{
    if (!m_isActive)
    {
        return;
    }

    // Parenting under a canvas can append a RectTransform during this pass.
    const auto count = m_components.size();
    for (size_t i = 0; i < count; ++i)
    {
        m_components[i]->FixedUpdate();
    }

    OnFixedUpdate();
}

void GameObject::LateUpdate()
{
    if (!m_isActive)
    {
        return;
    }

    OnLateUpdate();
}
