#pragma once

#include "Engine/Event/EventManager.h"
#include "Engine/GameObject/GameObject.h"
#include "Engine/Physics/PhysicsSystem.h"

#include "PulseDashRules.h"

#include <vector>

namespace PulseDash
{
	struct PlayerState
	{
		bool Grounded = false;
		bool Alive = false;
		bool Completed = false;
		float RotationRadians = 0.0f;
		int Attempts = 0;
	};

	class PlayerController
	{
	public:
		PlayerController(Engine::EventManager& events, Engine::GameObject& player,
		                 const std::vector<LevelObject>& level);

		PlayerController(const PlayerController&) = delete;
		PlayerController& operator=(const PlayerController&) = delete;

		void RequestSpawn();
		void BeginFrame();
		void RaiseJumpInput();
		void Simulate(float deltaTime);
		void DetectCollisions();

		const PlayerState& State() const;
		Engine::Vector2 PreviousPosition() const;

	private:
		void OnInput(const Engine::InputEventData& input);
		void OnCollision(const Engine::CollisionEventData& collision);
		void OnDeath(const Engine::DeathEventData& death);
		void OnSpawn(const Engine::SpawnEventData& spawn);
		void RaiseDeath(Engine::ObjectId cause);
		void LandOn(const LevelObject& surface);

		Engine::EventManager& m_Events;
		Engine::GameObject& m_Player;
		const std::vector<LevelObject>& m_Level;
		Engine::PhysicsSystem m_Physics{ Gravity };
		Engine::Vector2 m_PreviousPosition = StartPosition;
		PlayerState m_State;
		bool m_DeathRaisedThisFrame = false;

		Engine::ScopedSubscription m_InputSubscription;
		Engine::ScopedSubscription m_CollisionSubscription;
		Engine::ScopedSubscription m_DeathSubscription;
		Engine::ScopedSubscription m_SpawnSubscription;
	};
}
