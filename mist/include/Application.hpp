#pragma once
#include "Window.hpp"
#include "LayerStack.hpp"
#include "renderer/RenderAPI.hpp"
#include "ResourceManager.hpp"
#include "SceneManager.hpp"
#include "physics/Physics.hpp"

namespace mist {
	class Application {
	public:
		Application(const char* name = "Untitled");
		virtual ~Application();

		Application(const Application&) = delete;
		Application& operator=(const Application&) = delete;

		static Application& Get();

		void Run();
		void Quit();

		void PushLayer(Layer* layer);
		void PopLayer(Layer* layer);

		inline const float GetTime() const { return time; }
		inline const float GetDeltaTime() const { return deltaTime; }
		inline RenderAPI* GetRenderAPI() { return renderAPI; }
		inline Window* GetWindow() { return window; }
		inline const char* GetApplicationName() { return appName; }
		inline ResourceManager* GetResourceManager() { return &resourceManager; }
		inline SceneManager* GetSceneManager() { return &sceneManager; }
		inline float GetFPS() { return fps; }
	private:
		static Application* instance;
		
		const char* appName = "Untitled";
		bool running = true;
		float deltaTime = 0;
		float time = 0;
		float fps = 0;
		float frameTimer = 0;
		uint32_t frames = 0;
		LayerStack layerStack;
		ResourceManager resourceManager;
		Window* window;
		RenderAPI* renderAPI;
		SceneManager sceneManager;
		Physics physics;
	};
}