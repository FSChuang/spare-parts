#include "PlayerController.h"

#include <utility>

namespace PulseDash
{
	namespace
	{
		constexpr Engine::EventPriority InputPriority = Engine::EventPriority::High;
		constexpr Engine::EventPriority CollisionPriority = Engine::EventPriority::Normal;
		constexpr Engine::EventPriority DeathPriority = Engine::EventPriority::High;
		constexpr Engine::EventPriority SpawnPriority = Engine::EventPriority::Critical;
	}

	PlayerController::PlayerController(Engine::EventManager& events, Engine::GameObject& player,
	                                   const std::vector<LevelObject>& level)
		: m_Events(events), m_Player(player), m_Level(level)
	{
		m_InputSubscription = Engine::ScopedSubscription(
		    m_Events, Engine::EventType::Input,
		    [this](const Engine::Event& event) { OnInput(std::get<Engine::InputEventData>(event.Payload)); });
		m_CollisionSubscription = Engine::ScopedSubscription(
		    m_Events, Engine::EventType::Collision,
		    [this](const Engine::Event& event) { OnCollision(std::get<Engine::CollisionEventData>(event.Payload)); });
		m_DeathSubscription = Engine::ScopedSubscription(
		    m_Events, Engine::EventType::Death,
		    [this](const Engine::Event& event) { OnDeath(std::get<Engine::DeathEventData>(event.Payload)); });
		m_SpawnSubscription = Engine::ScopedSubscription(
		    m_Events, Engine::EventType::Spawn,
		    [this](const Engine::Event& event) { OnSpawn(std::get<Engine::SpawnEventData>(event.Payload)); });
	}

	void PlayerController::RequestSpawn()
	{
		m_Events.Raise(Engine::SpawnEventData{ m_Player.GetId(), StartPosition }, SpawnPriority);
	}

	void PlayerController::BeginFrame()
	{
		m_DeathRaisedThisFrame = false;
	}

	void PlayerController::RaiseJumpInput()
	{
		m_Events.Raise(Engine::InputEventData{ Engine::InputAction::ActionPrimary, true }, InputPriority);
	}

	void PlayerController::Simulate(float deltaTime)
	{
		if (!m_State.Alive || m_State.Completed)
		{
			return;
		}

		m_PreviousPosition = m_Player.GetPosition();
		Engine::Vector2 velocity = m_Player.GetVelocity();
		velocity.X = RunSpeed;
		m_Player.SetVelocity(velocity);

		const bool wasGrounded = m_State.Grounded;
		m_State.Grounded = false;
		m_Physics.Update(m_Player, deltaTime);
		if (!wasGrounded)
		{
			m_State.RotationRadians += AirRotationSpeed * deltaTime;
		}
	}

	void PlayerController::DetectCollisions()
	{
		if (!m_State.Alive || m_State.Completed)
		{
			return;
		}

		for (const LevelObject& object : m_Level)
		{
			bool contact = false;
			switch (object.Type)
			{
			case LevelObjectType::Block:
				contact = IsLandingContact(m_PreviousPosition, m_Player, object) ||
				          ObjectOverlapsRect(m_Player, object.Position, object.Size);
				break;
			case LevelObjectType::Spike:
				contact = ObjectOverlapsRect(m_Player, SpikeHitboxPosition(object), SpikeHitboxSize(object));
				break;
			case LevelObjectType::JumpPad:
				contact = IsLandingContact(m_PreviousPosition, m_Player, object) ||
				          ObjectOverlapsRect(m_Player, object.Position, object.Size);
				break;
			case LevelObjectType::Finish:
			case LevelObjectType::DeathZone:
				contact = ObjectOverlapsRect(m_Player, object.Position, object.Size);
				break;
			}

			if (contact)
			{
				m_Events.Raise(Engine::CollisionEventData{ m_Player.GetId(), object.Id }, CollisionPriority);
			}
		}
	}

	const PlayerState& PlayerController::State() const
	{
		return m_State;
	}

	Engine::Vector2 PlayerController::PreviousPosition() const
	{
		return m_PreviousPosition;
	}

	void PlayerController::OnInput(const Engine::InputEventData& input)
	{
		if (input.Action != Engine::InputAction::ActionPrimary || !input.Pressed ||
		    !m_State.Alive || m_State.Completed || !m_State.Grounded)
		{
			return;
		}

		Engine::Vector2 velocity = m_Player.GetVelocity();
		velocity.Y = JumpVelocity;
		m_Player.SetVelocity(velocity);
		m_State.Grounded = false;
	}

	void PlayerController::OnCollision(const Engine::CollisionEventData& collision)
	{
		if (collision.A != m_Player.GetId() || !m_State.Alive || m_State.Completed)
		{
			return;
		}

		const LevelObject* object = FindLevelObject(m_Level, collision.B);
		if (object == nullptr)
		{
			return;
		}

		switch (object->Type)
		{
		case LevelObjectType::Block:
			if (IsLandingContact(m_PreviousPosition, m_Player, *object))
			{
				LandOn(*object);
			}
			else
			{
				RaiseDeath(object->Id);
			}
			break;
		case LevelObjectType::Spike:
		case LevelObjectType::DeathZone:
			RaiseDeath(object->Id);
			break;
		case LevelObjectType::JumpPad:
			if (m_Player.GetVelocity().Y >= 0.0f)
			{
				Engine::Vector2 position = m_Player.GetPosition();
				position.Y = object->Position.Y - m_Player.GetSize().Y;
				m_Player.SetPosition(position);
				Engine::Vector2 velocity = m_Player.GetVelocity();
				velocity.Y = JumpPadVelocity;
				m_Player.SetVelocity(velocity);
				m_State.Grounded = false;
			}
			break;
		case LevelObjectType::Finish:
			m_State.Completed = true;
			m_State.Grounded = true;
			m_Player.SetVelocity({ 0.0f, 0.0f });
			m_State.RotationRadians = SnapToQuarterTurn(m_State.RotationRadians);
			break;
		}
	}

	void PlayerController::OnDeath(const Engine::DeathEventData& death)
	{
		if (death.Subject != m_Player.GetId() || !m_State.Alive || m_State.Completed)
		{
			return;
		}

		m_State.Alive = false;
		m_State.Grounded = false;
		m_Player.SetVelocity({ 0.0f, 0.0f });
		m_Events.Schedule(Engine::SpawnEventData{ m_Player.GetId(), StartPosition }, RestartDelay, SpawnPriority);
	}

	void PlayerController::OnSpawn(const Engine::SpawnEventData& spawn)
	{
		if (spawn.Subject != m_Player.GetId())
		{
			return;
		}

		m_Player.SetPosition(spawn.Position);
		m_Player.SetVelocity({ RunSpeed, 0.0f });
		m_PreviousPosition = spawn.Position;
		m_State.Grounded = false;
		m_State.Alive = true;
		m_State.Completed = false;
		m_State.RotationRadians = 0.0f;
		++m_State.Attempts;
	}

	void PlayerController::RaiseDeath(Engine::ObjectId cause)
	{
		if (m_DeathRaisedThisFrame || !m_State.Alive || m_State.Completed)
		{
			return;
		}
		m_DeathRaisedThisFrame = true;
		m_Events.Raise(Engine::DeathEventData{ m_Player.GetId(), cause }, DeathPriority);
	}

	void PlayerController::LandOn(const LevelObject& surface)
	{
		Engine::Vector2 position = m_Player.GetPosition();
		position.Y = surface.Position.Y - m_Player.GetSize().Y;
		m_Player.SetPosition(position);
		Engine::Vector2 velocity = m_Player.GetVelocity();
		velocity.Y = 0.0f;
		m_Player.SetVelocity(velocity);
		m_State.Grounded = true;
		m_State.RotationRadians = SnapToQuarterTurn(m_State.RotationRadians);
	}
}
