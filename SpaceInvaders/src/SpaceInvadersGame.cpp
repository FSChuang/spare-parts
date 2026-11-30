#include "SpaceInvadersGame.h"

#include <algorithm>
#include <utility>

namespace SpaceInvaders
{
	namespace
	{
		constexpr Engine::ObjectId PlayerId = 1;
	}

	Game::Game(std::function<double()> timeSource, FormationConfig formation)
		: m_TimeSource(std::move(timeSource)),
		  m_Events(m_TimeSource),
		  m_Formation(formation),
		  m_Player(PlayerId, Engine::ObjectType::Player, PlayerStart, PlayerSize),
		  m_InputSubscription(m_Events, Engine::EventType::Input,
		                      [this](const Engine::Event& event) { HandleInput(event); }),
		  m_CollisionSubscription(m_Events, Engine::EventType::Collision,
		                          [this](const Engine::Event& event) { HandleCollision(event); }),
		  m_DeathSubscription(m_Events, Engine::EventType::Death,
		                      [this](const Engine::Event& event) { HandleDeath(event); })
	{
		m_Player.SetVelocity({ 0.0f, 0.0f });
		Reset();
	}

	void Game::RaiseInput(Engine::InputAction action, bool pressed)
	{
		m_Events.Raise(Engine::InputEventData{ action, pressed });
	}

	void Game::DispatchEvents()
	{
		m_Events.DispatchDue();
	}

	void Game::Update(float deltaTime)
	{
		DispatchEvents();
		if (m_Completed || m_GameOver)
		{
			return;
		}

		MovePlayer(deltaTime);
		AdvanceFormation(m_Invaders.Live(), deltaTime, m_FormationDirection);
		m_Projectiles.Update(deltaTime);
		m_Projectiles.RemoveOffscreen();
		DetectCollisions();
		DispatchEvents();

		if (!m_Completed && ReachedDangerLine(m_Invaders.Live()))
		{
			m_GameOver = true;
			m_MovingLeft = false;
			m_MovingRight = false;
		}
	}

	void Game::DetectCollisions()
	{
		if (m_Completed || m_GameOver)
		{
			return;
		}
		for (const Projectile* projectile : m_Projectiles.Live())
		{
			for (const Invader* invader : m_Invaders.Live())
			{
				if (Intersects(projectile->Position, projectile->Size, invader->Position, invader->Size))
				{
					m_Events.Raise(Engine::CollisionEventData{ projectile->Id, invader->Id });
					break;
				}
			}
		}
	}

	void Game::Reset()
	{
		m_Projectiles.Clear();
		m_Invaders.Populate(m_Formation);
		m_Player.SetPosition(PlayerStart);
		m_Player.SetVelocity({ 0.0f, 0.0f });
		m_MovingLeft = false;
		m_MovingRight = false;
		m_Completed = false;
		m_GameOver = false;
		m_FormationDirection = 1.0f;
		m_NextFireAt = m_TimeSource();
		m_InitialInvaderCount = m_Invaders.Used();
	}

	void Game::HandleInput(const Engine::Event& event)
	{
		const auto& input = std::get<Engine::InputEventData>(event.Payload);
		switch (input.Action)
		{
		case Engine::InputAction::MoveLeft:
			m_MovingLeft = input.Pressed;
			break;
		case Engine::InputAction::MoveRight:
			m_MovingRight = input.Pressed;
			break;
		case Engine::InputAction::ActionPrimary:
			if (input.Pressed)
			{
				if (m_Completed || m_GameOver)
				{
					Reset();
				}
				else
				{
					TryFire();
				}
			}
			break;
		case Engine::InputAction::ActionSecondary:
			break;
		}
	}

	void Game::HandleCollision(const Engine::Event& event)
	{
		const auto& collision = std::get<Engine::CollisionEventData>(event.Payload);
		Projectile* projectile = m_Projectiles.Find(collision.A);
		Invader* invader = m_Invaders.Find(collision.B);
		if (projectile == nullptr || invader == nullptr)
		{
			return;
		}

		m_Projectiles.Destroy(projectile->Id);
		m_Events.Raise(Engine::DeathEventData{ invader->Id, collision.A });
	}

	void Game::HandleDeath(const Engine::Event& event)
	{
		const auto& death = std::get<Engine::DeathEventData>(event.Payload);
		if (m_Invaders.Destroy(death.Subject) && m_Invaders.Live().empty())
		{
			m_Completed = true;
			m_MovingLeft = false;
			m_MovingRight = false;
		}
	}

	void Game::MovePlayer(float deltaTime)
	{
		if (deltaTime <= 0.0f)
		{
			m_Player.SetVelocity({ 0.0f, 0.0f });
			return;
		}
		const float intent = static_cast<float>(m_MovingRight) - static_cast<float>(m_MovingLeft);
		const float velocity = intent * PlayerSpeed;
		Engine::Vector2 position = m_Player.GetPosition();
		position.X = std::clamp(position.X + velocity * deltaTime, 0.0f, ScreenWidth - PlayerSize.X);
		m_Player.SetPosition(position);
		m_Player.SetVelocity({ velocity, 0.0f });
	}

	void Game::TryFire()
	{
		const double now = m_TimeSource();
		if (now < m_NextFireAt)
		{
			return;
		}
		const Engine::Vector2 position{
			m_Player.GetPosition().X + (PlayerSize.X - ProjectileSize.X) * 0.5f,
			m_Player.GetPosition().Y - ProjectileSize.Y
		};
		if (m_Projectiles.TrySpawn(position))
		{
			m_NextFireAt = now + FireCooldown;
		}
	}

	const Engine::GameObject& Game::Player() const noexcept { return m_Player; }
	const InvaderField& Game::Invaders() const noexcept { return m_Invaders; }
	const ProjectileField& Game::Projectiles() const noexcept { return m_Projectiles; }
	bool Game::Completed() const noexcept { return m_Completed; }
	bool Game::GameOver() const noexcept { return m_GameOver; }
	float Game::FormationDirection() const noexcept { return m_FormationDirection; }
	float Game::RemainingRatio() const noexcept
	{
		return m_InitialInvaderCount == 0 ? 0.0f
		                                 : static_cast<float>(m_Invaders.Used()) /
		                                       static_cast<float>(m_InitialInvaderCount);
	}
	std::size_t Game::InitialInvaderCount() const noexcept { return m_InitialInvaderCount; }
	std::size_t Game::PendingEventCount() const noexcept { return m_Events.PendingCount(); }
}
