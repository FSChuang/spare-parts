#pragma once

#include "Engine/Event/EventManager.h"
#include "Engine/GameObject/GameObject.h"

#include "ParticleSystem.h"
#include "PlayerController.h"
#include "PulseDashAssets.h"
#include "PulseDashRules.h"

#include <functional>
#include <memory>
#include <vector>

namespace Engine
{
	class InputManager;
	class Renderer;
}

namespace PulseDash
{
	class Game
	{
	public:
		Game(std::function<double()> timeSource, const Assets& assets);

		void Update(Engine::InputManager& input, float deltaTime);
		void Render(Engine::Renderer& renderer) const;

	private:
		void SubscribeEffects();
		void DrawBackground(Engine::Renderer& renderer) const;
		void DrawLevel(Engine::Renderer& renderer) const;
		void DrawParticles(Engine::Renderer& renderer, bool foreground) const;
		void DrawProgress(Engine::Renderer& renderer) const;
		void DrawCompletion(Engine::Renderer& renderer) const;

		Engine::EventManager m_Events;
		std::function<double()> m_TimeSource;
		std::vector<LevelObject> m_Level;
		Engine::GameObject m_Player;
		ParticleSystem m_Particles;
		Assets m_Assets;
		HorizontalCamera m_Camera;
		std::unique_ptr<PlayerController> m_Controller;
		std::vector<Engine::ScopedSubscription> m_EffectSubscriptions;
	};
}
