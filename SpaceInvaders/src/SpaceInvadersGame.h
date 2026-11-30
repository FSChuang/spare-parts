#pragma once

#include "Engine/Event/EventManager.h"
#include "Engine/GameObject/GameObject.h"

#include "EntityPools.h"

#include <functional>

namespace SpaceInvaders
{
	class Game
	{
	public:
		Game(std::function<double()> timeSource, FormationConfig formation = {});

		void RaiseInput(Engine::InputAction action, bool pressed);
		void DispatchEvents();
		void Update(float deltaTime);
		/// Queues at most one CollisionEvent per live projectile; destruction happens on dispatch.
		void DetectCollisions();
		void Reset();

		const Engine::GameObject& Player() const noexcept;
		const InvaderField& Invaders() const noexcept;
		const ProjectileField& Projectiles() const noexcept;
		bool Completed() const noexcept;
		bool GameOver() const noexcept;
		float FormationDirection() const noexcept;
		float RemainingRatio() const noexcept;
		std::size_t InitialInvaderCount() const noexcept;
		std::size_t PendingEventCount() const noexcept;

	private:
		void HandleInput(const Engine::Event& event);
		void HandleCollision(const Engine::Event& event);
		void HandleDeath(const Engine::Event& event);
		void MovePlayer(float deltaTime);
		void TryFire();

		std::function<double()> m_TimeSource;
		Engine::EventManager m_Events;
		FormationConfig m_Formation;
		Engine::GameObject m_Player;
		InvaderField m_Invaders;
		ProjectileField m_Projectiles;
		Engine::ScopedSubscription m_InputSubscription;
		Engine::ScopedSubscription m_CollisionSubscription;
		Engine::ScopedSubscription m_DeathSubscription;
		bool m_MovingLeft = false;
		bool m_MovingRight = false;
		bool m_Completed = false;
		bool m_GameOver = false;
		float m_FormationDirection = 1.0f;
		double m_NextFireAt = 0.0;
		std::size_t m_InitialInvaderCount = 0;
	};
}
