#include "ArcadeGame.h"

#include "Engine/Input/InputManager.h"
#include "Engine/Renderer/Renderer.h"

#include <SDL3/SDL_scancode.h>

#include <algorithm>
#include <utility>

namespace SpaceInvaders
{
	namespace
	{
		constexpr Engine::Color Navy{ 2, 7, 18, 255 };
		constexpr Engine::Color Grid{ 20, 88, 82, 70 };
		constexpr Engine::Color Cyan{ 72, 255, 219, 255 };
		constexpr Engine::Color Lime{ 154, 255, 45, 255 };
		constexpr Engine::Color Amber{ 255, 179, 35, 255 };

		void DrawRect(Engine::Renderer& renderer, Engine::Vector2 position,
		              Engine::Vector2 size, Engine::Color color)
		{
			Engine::GameObject rectangle(0, Engine::ObjectType::Generic, position, size);
			rectangle.SetRender(color);
			renderer.DrawObject(rectangle);
		}
	}

	ArcadeGame::ArcadeGame(std::function<double()> timeSource, Assets assets)
		: m_Game(std::move(timeSource)), m_Assets(assets)
	{
	}

	void ArcadeGame::Update(Engine::InputManager& input, float deltaTime)
	{
		const bool leftHeld = input.IsKeyPressed(SDL_SCANCODE_A) || input.IsKeyPressed(SDL_SCANCODE_LEFT);
		const bool rightHeld = input.IsKeyPressed(SDL_SCANCODE_D) || input.IsKeyPressed(SDL_SCANCODE_RIGHT);
		// Queue restart/fire first so held movement is reapplied after a terminal-state reset.
		if (input.IsKeyJustPressed(SDL_SCANCODE_SPACE))
		{
			m_Game.RaiseInput(Engine::InputAction::ActionPrimary, true);
		}
		if (leftHeld != m_LeftWasHeld)
		{
			m_Game.RaiseInput(Engine::InputAction::MoveLeft, leftHeld);
			m_LeftWasHeld = leftHeld;
		}
		if (rightHeld != m_RightWasHeld)
		{
			m_Game.RaiseInput(Engine::InputAction::MoveRight, rightHeld);
			m_RightWasHeld = rightHeld;
		}
		m_Game.Update(deltaTime);
		if (m_Game.Completed() || m_Game.GameOver())
		{
			// The core deliberately clears movement at a terminal state. Reset these edge
			// caches so a still-held key is raised again when the next attempt starts.
			m_LeftWasHeld = false;
			m_RightWasHeld = false;
		}
	}

	void ArcadeGame::Render(Engine::Renderer& renderer) const
	{
		DrawBackground(renderer);
		for (const Invader* invader : m_Game.Invaders().Live())
		{
			const Engine::TextureId texture = invader->Row == 0 ? m_Assets.InvaderTwo : m_Assets.InvaderOne;
			renderer.DrawSprite(texture, invader->Position, invader->Size);
		}
		for (const Projectile* projectile : m_Game.Projectiles().Live())
		{
			renderer.DrawSprite(m_Assets.Projectile, projectile->Position, projectile->Size);
		}
		if (!m_Game.GameOver())
		{
			renderer.DrawSprite(m_Assets.Player, m_Game.Player().GetPosition(), m_Game.Player().GetSize());
		}
		DrawStatus(renderer);
		DrawTerminalOverlay(renderer);
	}

	void ArcadeGame::DrawBackground(Engine::Renderer& renderer) const
	{
		DrawRect(renderer, { 0.0f, 0.0f }, { ScreenWidth, ScreenHeight }, Navy);
		for (int index = 0; index < 42; ++index)
		{
			const float x = static_cast<float>((index * 173 + 47) % 1260) + 10.0f;
			const float y = static_cast<float>((index * 97 + 31) % 610) + 20.0f;
			const float size = index % 5 == 0 ? 3.0f : 1.5f;
			DrawRect(renderer, { x, y }, { size, size }, index % 3 == 0 ? Amber : Cyan);
		}
		for (float y = 82.0f; y < ScreenHeight; y += 46.0f)
		{
			DrawRect(renderer, { 0.0f, y }, { ScreenWidth, 1.0f }, Grid);
		}
		DrawRect(renderer, { 42.0f, DangerLineY }, { ScreenWidth - 84.0f, 2.0f }, { 255, 67, 90, 210 });
		for (float x = 42.0f; x < ScreenWidth - 42.0f; x += 32.0f)
		{
			DrawRect(renderer, { x, DangerLineY - 4.0f }, { 16.0f, 3.0f }, { 255, 67, 90, 150 });
		}
	}

	void ArcadeGame::DrawStatus(Engine::Renderer& renderer) const
	{
		constexpr Engine::Vector2 position{ 420.0f, 28.0f };
		constexpr Engine::Vector2 size{ 440.0f, 14.0f };
		DrawRect(renderer, position, size, { 12, 38, 50, 240 });
		const float destroyedRatio = 1.0f - std::clamp(m_Game.RemainingRatio(), 0.0f, 1.0f);
		DrawRect(renderer, { position.X + 3.0f, position.Y + 3.0f },
		         { (size.X - 6.0f) * destroyedRatio, size.Y - 6.0f }, Lime);
	}

	void ArcadeGame::DrawTerminalOverlay(Engine::Renderer& renderer) const
	{
		if (!m_Game.Completed() && !m_Game.GameOver())
		{
			return;
		}
		const Engine::Color accent = m_Game.Completed() ? Lime : Engine::Color{ 255, 67, 90, 255 };
		DrawRect(renderer, { 0.0f, 0.0f }, { ScreenWidth, ScreenHeight }, { 0, 5, 15, 165 });
		DrawRect(renderer, { 390.0f, 255.0f }, { 500.0f, 270.0f }, { 5, 18, 28, 245 });
		DrawRect(renderer, { 402.0f, 267.0f }, { 476.0f, 246.0f }, { accent.R, accent.G, accent.B, 50 });
		if (m_Game.Completed())
		{
			DrawRect(renderer, { 535.0f, 390.0f }, { 80.0f, 22.0f }, accent);
			DrawRect(renderer, { 602.0f, 348.0f }, { 180.0f, 22.0f }, accent);
		}
		else
		{
			DrawRect(renderer, { 535.0f, 355.0f }, { 210.0f, 24.0f }, accent);
			DrawRect(renderer, { 535.0f, 425.0f }, { 210.0f, 24.0f }, accent);
		}
		// Pulsing-looking static bars communicate that Space restarts without a font system.
		for (int index = 0; index < 5; ++index)
		{
			DrawRect(renderer, { 550.0f + static_cast<float>(index) * 40.0f, 482.0f },
			         { 22.0f, 5.0f }, accent);
		}
	}
}
