#include "global/Scene.hpp"
#include "global/gameObject.hpp"
#include <algorithm>
#include "components/TransformComponent.hpp"
#include "components/CameraComponent.hpp"
#include "components/Renderer/RenderComponent.hpp"
#include "components/Renderer/UI/CanvasComponent.hpp"
#include "components/Collider/ColliderComponent.hpp"
#include "global/Inputs.hpp"
#include "Physics/PhysicsSystem.hpp"

unsigned int Scene::m_curUID = 0;
Scene *Scene::m_curScene = nullptr;

Scene::Scene(std::string name)
{
    if (name == "")
    {
        name = "Scene_" + std::to_string(m_curUID);
        m_curUID++;
    }

    m_name = name;
    m_gameObjects = {};
    m_gameObjectsToDestroy = {};
    m_renderCam = nullptr;

    if (m_curScene == nullptr)
    {
        m_curScene = this;
    }
}

Scene::~Scene()
{
    for (GameObject *curGo : m_gameObjects)
    {
        delete curGo;
    }

    m_gameObjects.clear();

    if (m_curScene == this)
    {
        m_curScene = nullptr;
    }
}

void Scene::Start()
{
    StartPendingGameObjects();
}

void Scene::Update()
{
    StartPendingGameObjects();

    m_fixedUpdateTimer += GetFrameTime();

    int maxNbrIteration = 5;

    // Fixed Update
    while (m_fixedUpdateTimer >= 1.f / FIXED_UPDATE_FREQUENCY && maxNbrIteration > 0)
    {
        // ColliderComponent::CheckCollisions();
        PhysicsSystem::FixedUpdate();
        m_fixedUpdateTimer -= 1.f / FIXED_UPDATE_FREQUENCY;
        maxNbrIteration--;

        for (int i = m_gameObjects.size() - 1; i >= 0; i--)
        {
            if (m_gameObjects[i]->IsInit())
            {
                m_gameObjects[i]->FixedUpdate();
            }
        }
    }

    if (maxNbrIteration == 0)
        m_fixedUpdateTimer = std::fmod(m_fixedUpdateTimer, 1.f / FIXED_UPDATE_FREQUENCY);

    Inputs::Update();

    // Update
    for (int i = m_gameObjects.size() - 1; i >= 0; i--)
    {
        if (m_gameObjects[i]->IsDestroyed())
        {
            auto it = std::find(m_gameObjectsToStart.begin(), m_gameObjectsToStart.end(), m_gameObjects[i]);
            if (it != m_gameObjectsToStart.end())
            {
                m_gameObjectsToStart.erase(it);
            }

            m_gameObjectsToDestroy.push_back(m_gameObjects[i]);
            continue;
        }

        if (m_gameObjects[i]->IsInit())
        {
            m_gameObjects[i]->Update();
        }
    }

    // Late Update
    for (int i = m_gameObjects.size() - 1; i >= 0; i--)
    {
        if (m_gameObjects[i]->IsDestroyed())
        {
            continue;
        }

        if (m_gameObjects[i]->IsInit())
        {
            m_gameObjects[i]->LateUpdate();
        }
    }

    // Check destroyed Component
    for (GameObject *go : m_gameObjects)
    {
        if (!go->IsDestroyed())
        {
            go->CheckDestroyComponent();
        }
    }

    // Check destroyed GameObjects
    for (int i = m_gameObjectsToDestroy.size() - 1; i >= 0; i--)
    {
        GameObject *goToDestroy = m_gameObjectsToDestroy[i];

        auto it = std::find(m_gameObjects.begin(), m_gameObjects.end(), goToDestroy);
        if (it != m_gameObjects.end())
        {
            m_gameObjects.erase(it);
        }

        delete goToDestroy;
    }

    m_gameObjectsToDestroy.clear();
}

void Scene::Render()
{
    BeginDrawing();
    ClearBackground(BLACK);

    if (m_renderCam && m_renderCam->GetActive())
        m_renderCam->PushMatrix();

    // GameObject render
    std::vector<RenderComponent *> m_renderers = ComponentBase::GetInstancesAssignable<RenderComponent>();

    std::sort(m_renderers.begin(), m_renderers.end(),
              [](RenderComponent *a, RenderComponent *b)
              {
                  return a->GetOwner()->GetTransform()->GetPos().z < b->GetOwner()->GetTransform()->GetPos().z;
              });

    for (RenderComponent *renderComp : m_renderers)
    {
        renderComp->Render();
    }

    if (m_renderCam && m_renderCam->GetActive())
        rlPopMatrix();

    // UI
    for (CanvasComponent *canvasComp : ComponentBase::GetInstancesOfType<CanvasComponent>())
    {
        canvasComp->Render();
    }

    if (DRAW_DEBUG)
    {
        for (ColliderComponent *colComp : ComponentBase::GetInstancesAssignable<ColliderComponent>())
        {
            colComp->DrawDebug();
        }

        for (RectTransformComponent *rectTransformComp : ComponentBase::GetInstancesAssignable<RectTransformComponent>())
        {
            rectTransformComp->DebugRender();
        }
    }

    EndDrawing();
}

void Scene::RemoveGameObject(GameObject *gameObject)
{
    auto it = std::find(m_gameObjects.begin(), m_gameObjects.end(), gameObject);
    if (it != m_gameObjects.end())
    {
        (*it)->Destroy();
    }
}

CameraComponent *Scene::GetCam()
{
    return m_renderCam;
}

void Scene::SetCam(CameraComponent *camComp)
{
    m_renderCam = camComp;
}

void Scene::ClearCam(size_t camUID)
{
    if (m_renderCam != nullptr && m_renderCam->GetUID() == camUID)
    {
        m_renderCam = nullptr;
    }
}

Scene *Scene::GetScene()
{
    return m_curScene;
}

GameObject *Scene::FindGameObject(std::string name)
{
    for (GameObject *curGo : m_gameObjects)
    {
        if (curGo->GetName() == name)
        {
            return curGo;
        }
    }

    return nullptr;
}

void Scene::StartPendingGameObjects()
{
    std::vector<GameObject *> pending;
    pending.swap(m_gameObjectsToStart);

    for (GameObject *go : pending)
    {
        if (!go->IsDestroyed())
        {
            go->Start();
        }
    }
}
