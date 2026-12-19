#pragma once

#include "global/definitions.hpp"
#include "components/Component.hpp"
#include "components/TransformComponent.hpp"
#include "components/RectTransformComponent.hpp"
#include "components/Renderer/UI/CanvasComponent.hpp"
#include "global/EventSet.hpp"
#include <functional>

class ColliderComponent;

class GameObject
{
    static unsigned int m_curUID;
    unsigned int m_uid;

    static std::vector<GameObject *> m_persistentObjects;

    std::string m_name;
    std::vector<ComponentBase *> m_components = {};

    TransformComponent *m_transformComp = nullptr;

    EventSet m_events;

    bool m_isInit = false;
    bool m_isActive = true;
    bool m_isDestroyed = false;

    template <typename T, typename... Args>
    T *AddComponentInternal(Args &&...args);

protected:
    virtual void OnUpdate();
    virtual void OnFixedUpdate();
    virtual void OnLateUpdate();

    void DontDestroyOnLoad();

public:
    GameObject(std::string name = "");
    virtual ~GameObject();

    virtual void Start();
    void Update();
    void FixedUpdate();
    void LateUpdate();

    template <typename... Components>
    void AddComponents();
    template <typename T, typename... Args>
    T *AddComponent(Args &&...args);
    template <typename T>
    T *GetComponent();
    template <typename T>
    std::vector<T *> GetComponents();
    template <typename T>
    void RemoveComponent();

    std::string GetName();
    TransformComponent *GetTransform();
    RectTransformComponent *GetRectTransform() { return GetComponent<RectTransformComponent>(); }
    RectTransformComponent *EnsureRectTransform();

    virtual void OnCollisionEnter(ColliderComponent *collider);
    virtual void OnCollisionExit(ColliderComponent *collider);

    void SetActive(bool active);
    bool GetActive() const { return m_isActive; }

    void Destroy();
    bool IsDestroyed() const { return m_isDestroyed; }

    bool IsInit();

    void RegisterEvent(std::function<void()> unregisterMethod);

    static void DestroyPersistentObjects();

    size_t GetUID();
};

template <typename... Components>
inline void GameObject::AddComponents()
{
    (GameObject::AddComponent<Components>(), ...);
}

template <typename T, typename... Args>
T *GameObject::AddComponent(Args &&...args)
{
    static_assert(std::is_base_of_v<ComponentBase, T>, "(GameObject::AddComponent) T must inherit from Component");
    static_assert(!std::is_base_of_v<TransformComponent, T>, "(GameObject::AddComponent) You can't manually add a TransformComponent to a Gameobject.");

    return AddComponentInternal<T>(std::forward<Args>(args)...);
}

template <typename T, typename... Args>
T *GameObject::AddComponentInternal(Args &&...args)
{
    T *newComponent = new T(std::forward<Args>(args)...);

    for (ComponentBase *curComponent : m_components)
    {
        if (typeid(*curComponent) == typeid(*newComponent))
        {
            TraceLog(LOG_WARNING, "You tried adding a component already present on this gameobject");

            delete newComponent;
            return nullptr;
        }
    }

    if constexpr (std::is_same_v<T, TransformComponent>)
    {
        m_transformComp = newComponent;
    }

    m_components.push_back(newComponent);
    newComponent->Init(this);

    for (ComponentBase *component : m_components)
    {
        if (component != newComponent)
        {
            component->OnComponentAdded(newComponent);
        }
    }

    return newComponent;
}

template <typename T>
T *GameObject::GetComponent()
{
    for (ComponentBase *comp : m_components)
    {
        if (T *castedComp = dynamic_cast<T *>(comp))
        {
            return castedComp;
        }
    }

    return nullptr;
}

template <typename T>
std::vector<T *> GameObject::GetComponents()
{
    std::vector<T *> comps;

    for (ComponentBase *comp : m_components)
    {
        if (T *castedComp = dynamic_cast<T *>(comp))
        {
            comps.push_back(castedComp);
        }
    }

    return comps;
}

template <typename T>
inline void GameObject::RemoveComponent()
{
    ComponentBase *comp = GetComponent<T>();
    if (comp != nullptr)
    {
        if (comp == m_transformComp)
        {
            TraceLog(LOG_WARNING, "A GameObject must keep its TransformComponent");
            return;
        }

        m_components.erase(std::remove(m_components.begin(), m_components.end(), comp), m_components.end());

        for (ComponentBase *component : m_components)
        {
            component->OnComponentRemoved(comp);
        }

        delete comp;
        comp = nullptr;
    }
}
