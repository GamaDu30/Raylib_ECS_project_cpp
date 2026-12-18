#include "global/definitions.hpp"
#include "resource_dir.h" // utility header for SearchAndSetResourceDir
#include "components/Renderer/UI/CanvasComponent.hpp"
#include "global/gameObject.hpp"
#include "global/Scene.hpp"
#include "global/Inputs.hpp"

#include "components/CameraComponent.hpp"
#include "gameSample/Bird.hpp"
#include "gameSample/PipeManager.hpp"
#include "gameSample/UI.hpp"
#include "gameSample/GameManager.hpp"
#include "components/Renderer/UI/TextComponent.hpp"
#include "components/RigidBodyComponent.hpp"
#include "components/Renderer/SpriteRenderer.hpp"
#include "components/Collider/RectCollider.hpp"
#include "components/Collider/CircleCollider.hpp"

void Init()
{
	// Tell the window to use vsync and work on high DPI displays
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI | FLAG_WINDOW_RESIZABLE);
	SetTraceLogLevel(LOG_DEBUG);
	// Create the window and OpenGL context
	InitWindow(1280, 720, "ECS");

	// Utility function from resource_dir.h to find the resources folder and set it as the current working directory so we can load from it
	SearchAndSetResourceDir("resources");

	// const char *cwd = GetWorkingDirectory();
	// TraceLog(LOG_INFO, "Current working directory: %s", cwd);

	Inputs::Init();
}

int main()
{
	Init();

	Scene *scene = new Scene("Game");

	// GameObject *camera = scene->CreateGameObject<GameObject>("Camera");
	// camera->AddComponent<CameraComponent>()->SetBgColor(raylib::Color(135, 206, 235));
	// // camera->GetComponent<CameraComponent>()->SetTarget(bird->GetTransform());

	// Bird *bird = scene->CreateGameObject<Bird>("Player");
	// PipeManager *pipe = scene->CreateGameObject<PipeManager>("PipeManager");

	// UI *ui = scene->CreateGameObject<UI>("UI");

	// GameObject *movingCube1 = scene->CreateGameObject("movingCube1");
	// movingCube1->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.15f, SCREEN_H * 0.2f, 0.f);
	// movingCube1->AddComponent<RectCollider>(raylib::Vector2(50, 50));
	// movingCube1->AddComponent<RigidBodyComponent>()->SetVelocity(raylib::Vector2(1, 2));
	// movingCube1->GetComponent<TransformComponent>()->GetRotation() = PI * 0.2f;
	// movingCube1->GetComponent<RigidBodyComponent>()->AddTorque(100000.f);

	GameObject *movingCircle = scene->CreateGameObject("movingCircle");
	movingCircle->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.2f, SCREEN_H * 0.2f, 0.f);
	movingCircle->AddComponent<CircleCollider>(30);
	movingCircle->AddComponent<RigidBodyComponent>()->SetVelocity(raylib::Vector2(100, 2));
	movingCircle->GetComponent<RigidBodyComponent>()->SetMass(1000);

	movingCircle = scene->CreateGameObject("movingCircle");
	movingCircle->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.8f, SCREEN_H * 0.2f, 0.f);
	movingCircle->AddComponent<CircleCollider>(20);
	movingCircle->AddComponent<RigidBodyComponent>()->SetVelocity(raylib::Vector2(-1000, 2));
	movingCircle->GetComponent<RigidBodyComponent>()->SetMass(100);

	// GameObject *staticCube2 = scene->CreateGameObject("staticCube2");
	// staticCube2->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.2f, SCREEN_H * 0.4f, 0.f);
	// staticCube2->AddComponent<RectCollider>(raylib::Vector2(400, 50));
	// staticCube2->GetComponent<TransformComponent>()->GetRotation() = PI * 0.1f;

	// GameObject *staticCube3 = scene->CreateGameObject("staticCube3");
	// staticCube3->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.75f, SCREEN_H * 0.75f, 0.f);
	// staticCube3->AddComponent<RectCollider>(raylib::Vector2(500, 50));
	// staticCube3->GetComponent<TransformComponent>()->GetRotation() = -PI * 0.1f;

	// GameObject *staticCube4 = scene->CreateGameObject("staticCube4");
	// staticCube4->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.5f, SCREEN_H * 0.55f, 0.f);
	// staticCube4->AddComponent<RectCollider>(raylib::Vector2(300, 50));
	// staticCube4->AddComponent<RigidBodyComponent>()->UseGravity(false);

	// GameObject *staticCube5 = scene->CreateGameObject("staticCube5");
	// staticCube5->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.3f, SCREEN_H * 0.9f, 0.f);
	// staticCube5->AddComponent<RectCollider>(raylib::Vector2(600, 50));

	// GameObject *staticCube6 = scene->CreateGameObject("staticCube6");
	// staticCube6->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.1f, SCREEN_H * 0.8f, 0.f);
	// staticCube6->AddComponent<RectCollider>(raylib::Vector2(50, 50));

	GameObject *border = scene->CreateGameObject("border");
	border->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.5f, SCREEN_H * 0.01f, 0.f);
	border->AddComponent<RectCollider>(raylib::Vector2(SCREEN_W * 0.95f, 10));

	border = scene->CreateGameObject("border");
	border->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.5f, SCREEN_H * 0.99f, 0.f);
	border->AddComponent<RectCollider>(raylib::Vector2(SCREEN_W * 0.95f, 10));

	border = scene->CreateGameObject("border");
	border->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.01f, SCREEN_H * 0.5f, 0.f);
	border->AddComponent<RectCollider>(raylib::Vector2(10, SCREEN_H * 0.95f));

	border = scene->CreateGameObject("border");
	border->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.99f, SCREEN_H * 0.5f, 0.f);
	border->AddComponent<RectCollider>(raylib::Vector2(10, SCREEN_H * 0.95f));

	// game loop
	Scene::GetScene()
		->Start();

	int t = 0;
	bool slowMotion = false;
	float d = 0.f;

	while (!shouldExit && !WindowShouldClose())
	{
		// staticCube4->GetTransform()->GetPos() = raylib::Vector3(SCREEN_W * 0.5f, SCREEN_H * 0.55f + sin(d * 5) * 20, 0.f);
		// d += GetFrameTime();

		DrawText(TextFormat("%.0f", 1.f / GetFrameTime()), 10, 10, 30, WHITE);

		if (IsKeyPressed(KEY_SPACE))
		{
			// slowMotion = !slowMotion;
		}

		if (!slowMotion || ++t >= 10)
		{
			Scene::GetScene()->Update();
			t = 0;
		}

		Scene::GetScene()->Render();
	}

	delete Scene::GetScene();
	GameObject::DestroyPersistentObjects();

	CloseWindow();
	return 0;
}

// TODO:

// Make generalized asset manager like in Sprite for every type of asset (texture, audio, font, etc...)
// ColliderComponent: Optimize collision by doing a AABB of each collider before doing a precise check
// Scene: Load / Unload and persistent GameObjects between scenes
// TransformComponent pos/scale/rotation: if there are performance issues -> change with getter/setter

// Prefab System
// Make visual editor// Make visual editor
