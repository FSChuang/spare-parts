#pragma once

#include "SpaceInvadersAssets.h"
#include "SpaceInvadersGame.h"

#include <functional>

namespace Engine
{
	class InputManager;
	class Renderer;
}

namespace SpaceInvaders
{
	class ArcadeGame
	{
	public:
		ArcadeGame(std::function<double()> timeSource, Assets assets);

		void Update(Engine::InputManager& input, float deltaTime);
		void Render(Engine::Renderer& renderer) const;

	private:
		void DrawBackground(Engine::Renderer& renderer) const;
		void DrawStatus(Engine::Renderer& renderer) const;
		void DrawTerminalOverlay(Engine::Renderer& renderer) const;

		Game m_Game;
		Assets m_Assets;
		bool m_LeftWasHeld = false;
		bool m_RightWasHeld = false;
	};
}
