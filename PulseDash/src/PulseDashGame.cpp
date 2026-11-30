#include "PulseDashGame.h"

#include "Engine/Input/InputManager.h"
#include "Engine/Renderer/Renderer.h"

#include <SDL3/SDL_scancode.h>

#include <algorithm>
#include <cmath>

namespace PulseDash
{
	namespace
	{
		constexpr Engine::ObjectId PlayerId = 1;
		constexpr float TileSize = 64.0f;
		constexpr Engine::Color Background{ 7, 8, 30, 255 };
		constexpr Engine::Color Grid{ 48, 55, 120, 55 };
		constexpr Engine::Color DistantCyan{ 20, 180, 220, 32 };
		constexpr Engine::Color DistantMagenta{ 220, 25, 170, 26 };
		constexpr Engine::Color ProgressTrack{ 18, 22, 58, 230 };
		constexpr Engine::Color ProgressFill{ 30, 235, 255, 255 };
		constexpr Engine::Color ProgressTip{ 255, 35, 205, 255 };

		void DrawRect(Engine::Renderer& renderer, Engine::Vector2 position,
		              Engine::Vector2 size, Engine::Color color)
		{
			Engine::GameObject rectangle(0, Engine::ObjectType::Generic, position, size);
			rectangle.SetRender(color);
			renderer.DrawObject(rectangle);
		}
	}

	Game::Game(std::function<double()> timeSource, const Assets& assets)
		: m_Events(timeSource),
		  m_TimeSource(std::move(timeSource)),
		  m_Level(BuildLevel()),
		  m_Player(PlayerId, Engine::ObjectType::Player, StartPosition, { PlayerSize, PlayerSize }),
		  m_Particles(ParticlePoolCapacity),
		  m_Assets(assets)
	{
		m_Player.SetVelocity({ 0.0f, 0.0f });
		m_Controller = std::make_unique<PlayerController>(m_Events, m_Player, m_Level);
		SubscribeEffects();
		m_Controller->RequestSpawn();
	}

	void Game::Update(Engine::InputManager& input, float deltaTime)
	{
		m_Controller->BeginFrame();
		if (input.IsKeyJustPressed(SDL_SCANCODE_SPACE) || input.IsKeyJustPressed(SDL_SCANCODE_UP))
		{
			m_Controller->RaiseJumpInput();
		}

		// Input and any delayed Spawn are applied before movement.
		m_Events.DispatchDue();
		if (m_Controller->State().Alive && !m_Controller->State().Completed)
		{
			m_Controller->Simulate(deltaTime);
			m_Controller->DetectCollisions();
			// Collision -> Death runs here; delayed Spawn remains queued for a future update.
			m_Events.DispatchDue();
		}

		if (m_Controller->State().Alive && !m_Controller->State().Completed)
		{
			m_Camera.Update(m_Player.GetPosition().X);
			m_Particles.EmitTrail(m_Player.GetPosition(), m_TimeSource());
		}
		m_Particles.Update(deltaTime);
	}

	void Game::Render(Engine::Renderer& renderer) const
	{
		DrawBackground(renderer);
		DrawLevel(renderer);
		DrawParticles(renderer, false);

		if (m_Controller->State().Alive)
		{
			Engine::Vector2 screenPosition = m_Player.GetPosition();
			screenPosition.X -= m_Camera.X();
			renderer.DrawSprite(m_Assets.Player, screenPosition, m_Player.GetSize(),
			                    m_Controller->State().RotationRadians);
		}

		DrawParticles(renderer, true);
		DrawProgress(renderer);
		if (m_Controller->State().Completed)
		{
			DrawCompletion(renderer);
		}
	}

	void Game::SubscribeEffects()
	{
		m_EffectSubscriptions.emplace_back(
		    m_Events, Engine::EventType::Death,
		    [this](const Engine::Event& event)
		    {
			    const auto& death = std::get<Engine::DeathEventData>(event.Payload);
			    if (death.Subject == m_Player.GetId())
			    {
				    Engine::Vector2 position = m_Player.GetPosition();
				    m_Particles.SpawnDeathBurst({ position.X + PlayerSize * 0.5f,
				                                    position.Y + PlayerSize * 0.5f });
			    }
		    });
		m_EffectSubscriptions.emplace_back(
		    m_Events, Engine::EventType::Spawn,
		    [this](const Engine::Event& event)
		    {
			    const auto& spawn = std::get<Engine::SpawnEventData>(event.Payload);
			    if (spawn.Subject == m_Player.GetId())
			    {
				    m_Particles.Clear();
				    m_Particles.BeginTrail(m_TimeSource());
				    m_Camera.Reset();
			    }
		    });
	}

	void Game::DrawBackground(Engine::Renderer& renderer) const
	{
		DrawRect(renderer, { 0.0f, 0.0f }, { ScreenWidth, ScreenHeight }, Background);
		const float parallax = std::fmod(m_Camera.X() * 0.18f, 180.0f);
		for (int index = -1; index < 11; ++index)
		{
			const float x = static_cast<float>(index) * 180.0f - parallax;
			const float height = 170.0f + static_cast<float>((index + 12) % 4) * 55.0f;
			DrawRect(renderer, { x, GroundY - height }, { 72.0f, height },
			         index % 2 == 0 ? DistantCyan : DistantMagenta);
		}
		for (float x = -std::fmod(m_Camera.X() * 0.35f, 80.0f); x < ScreenWidth; x += 80.0f)
		{
			DrawRect(renderer, { x, 0.0f }, { 2.0f, GroundY }, Grid);
		}
		for (float y = 120.0f; y < GroundY; y += 80.0f)
		{
			DrawRect(renderer, { 0.0f, y }, { ScreenWidth, 2.0f }, Grid);
		}
	}

	void Game::DrawLevel(Engine::Renderer& renderer) const
	{
		for (const LevelObject& object : m_Level)
		{
			const float screenX = object.Position.X - m_Camera.X();
			if (screenX + object.Size.X < -TileSize || screenX > ScreenWidth + TileSize)
			{
				continue;
			}

			switch (object.Type)
			{
			case LevelObjectType::Block:
			{
				Engine::TextureId texture = object.Size.Y >= GroundThickness ? m_Assets.Ground : m_Assets.Block;
				const int columnCount = static_cast<int>(std::ceil(object.Size.X / TileSize));
				const int rowCount = static_cast<int>(std::ceil(object.Size.Y / TileSize));
				for (int row = 0; row < rowCount; ++row)
				{
					for (int column = 0; column < columnCount; ++column)
					{
						const float x = screenX + static_cast<float>(column) * TileSize;
						if (x + TileSize < 0.0f || x > ScreenWidth)
						{
							continue;
						}
						const float width = std::min(TileSize, object.Size.X - static_cast<float>(column) * TileSize);
						const float height = std::min(TileSize, object.Size.Y - static_cast<float>(row) * TileSize);
						renderer.DrawSprite(texture,
						                    { x, object.Position.Y + static_cast<float>(row) * TileSize },
						                    { width, height });
					}
				}
				break;
			}
			case LevelObjectType::Spike:
				renderer.DrawSprite(m_Assets.Spike, { screenX, object.Position.Y }, object.Size);
				break;
			case LevelObjectType::JumpPad:
				renderer.DrawSprite(m_Assets.JumpPad,
				                    { screenX, object.Position.Y - 12.0f },
				                    { object.Size.X, object.Size.Y + 24.0f });
				break;
			case LevelObjectType::Finish:
				renderer.DrawSprite(m_Assets.FinishPortal,
				                    { screenX - 28.0f, object.Position.Y - 24.0f },
				                    { object.Size.X + 56.0f, object.Size.Y + 48.0f });
				break;
			case LevelObjectType::DeathZone:
				break;
			}
		}
	}

	void Game::DrawParticles(Engine::Renderer& renderer, bool foreground) const
	{
		for (const Particle* particle : m_Particles.LiveParticles())
		{
			if (particle->Foreground != foreground)
			{
				continue;
			}
			const float lifeRatio = std::clamp(particle->Lifetime / particle->MaxLifetime, 0.0f, 1.0f);
			Engine::Color color = particle->Color;
			color.A = static_cast<std::uint8_t>(static_cast<float>(color.A) * lifeRatio);
			const float size = std::max(2.0f, particle->Size * lifeRatio);
			DrawRect(renderer,
			         { particle->Position.X - m_Camera.X() - size * 0.5f, particle->Position.Y - size * 0.5f },
			         { size, size }, color);
		}
	}

	void Game::DrawProgress(Engine::Renderer& renderer) const
	{
		constexpr Engine::Vector2 position{ 180.0f, 34.0f };
		constexpr Engine::Vector2 size{ 1240.0f, 18.0f };
		const float progress = m_Controller->State().Completed ? 1.0f : ProgressForPlayer(m_Player.GetPosition().X);
		DrawRect(renderer, position, size, ProgressTrack);
		DrawRect(renderer, { position.X + 3.0f, position.Y + 3.0f },
		         { (size.X - 6.0f) * progress, size.Y - 6.0f }, ProgressFill);
		const float tipX = position.X + (size.X - 6.0f) * progress;
		DrawRect(renderer, { tipX, position.Y }, { 5.0f, size.Y }, ProgressTip);
	}

	void Game::DrawCompletion(Engine::Renderer& renderer) const
	{
		DrawRect(renderer, { 0.0f, 0.0f }, { ScreenWidth, ScreenHeight }, { 8, 14, 40, 120 });
		DrawRect(renderer, { 360.0f, 250.0f }, { 880.0f, 300.0f }, { 20, 230, 255, 65 });
		DrawRect(renderer, { 390.0f, 280.0f }, { 820.0f, 240.0f }, { 255, 25, 200, 70 });
		DrawRect(renderer, { 420.0f, 310.0f }, { 760.0f, 180.0f }, { 10, 12, 38, 235 });
		// A large geometric check mark, requiring no font system.
		DrawRect(renderer, { 660.0f, 395.0f }, { 90.0f, 24.0f }, { 30, 240, 255, 255 });
		DrawRect(renderer, { 735.0f, 350.0f }, { 220.0f, 24.0f }, { 30, 240, 255, 255 });
	}
}
