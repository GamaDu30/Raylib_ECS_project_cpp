#pragma once

#include "global/definitions.hpp"

class GameObject;
class CameraComponent;

class Scene
{
    static unsigned int m_curUID;
    static Scene *m_curScene;

    std::string m_name;

    std::vector<GameObject *> m_gameObjects;
    std::vector<GameObject *> m_gameObjectsToStart;
    std::vector<GameObject *> m_gameObjectsToDestroy;

    CameraComponent *m_renderCam;

    float m_fixedUpdateTimer = 0.f;

public:
    Scene(std::string name = "");
    ~Scene();

    void Start();
    void Update();
    void Render();

    template <typename T = GameObject>
    T *CreateGameObject(std::string name = "");
    void RemoveGameObject(GameObject *gameObject);

    CameraComponent *GetCam();
    void SetCam(CameraComponent *camComp);
    void ClearCam(size_t camUID);

    static Scene *GetScene();

    GameObject *FindGameObject(std::string name);

    void StartPendingGameObjects();
};

template <typename T>
T *Scene::CreateGameObject(std::string name)
{
    static_assert(std::is_base_of_v<GameObject, T>, "(Scene::CreateGameObject) T must inherit from GameObject");

    T *newGo = new T(name);

    m_gameObjects.push_back(newGo);
    m_gameObjectsToStart.push_back(newGo);

    return newGo;
};