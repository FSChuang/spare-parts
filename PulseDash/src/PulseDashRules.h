#pragma once

#include "Engine/Core/Core.h"
#include "Engine/GameObject/GameObject.h"

#include <vector>

namespace PulseDash
{
	constexpr float ScreenWidth = 1600.0f;
	constexpr float ScreenHeight = 900.0f;
	constexpr float GroundY = 760.0f;
	constexpr float GroundThickness = 140.0f;
	constexpr float PlayerSize = 48.0f;
	constexpr float RunSpeed = 300.0f;
	constexpr float Gravity = 1850.0f;
	constexpr float JumpVelocity = -720.0f;
	constexpr float JumpPadVelocity = -980.0f;
	constexpr float AirRotationSpeed = 5.8f;
	constexpr double RestartDelay = 0.75;
	constexpr float CameraAnchorX = 420.0f;
	constexpr float FinishX = 17000.0f;
	constexpr Engine::Vector2 StartPosition{ 160.0f, GroundY - PlayerSize };

	enum class LevelObjectType
	{
		Block,
		Spike,
		JumpPad,
		Finish,
		DeathZone
	};

	struct LevelObject
	{
		Engine::ObjectId Id;
		LevelObjectType Type;
		Engine::Vector2 Position;
		Engine::Vector2 Size;
	};

	std::vector<LevelObject> BuildLevel();
	const LevelObject* FindLevelObject(const std::vector<LevelObject>& level, Engine::ObjectId id);

	bool RectsOverlap(Engine::Vector2 aPosition, Engine::Vector2 aSize,
	                  Engine::Vector2 bPosition, Engine::Vector2 bSize);
	bool ObjectOverlapsRect(const Engine::GameObject& object, Engine::Vector2 position, Engine::Vector2 size);
	Engine::Vector2 SpikeHitboxPosition(const LevelObject& spike);
	Engine::Vector2 SpikeHitboxSize(const LevelObject& spike);
	bool IsLandingContact(Engine::Vector2 previousPlayerPosition, const Engine::GameObject& player,
	                      const LevelObject& surface);

	float CameraXForPlayer(float playerX);
	float ProgressForPlayer(float playerX);
	float SnapToQuarterTurn(float radians);

	class HorizontalCamera
	{
	public:
		void Update(float playerX);
		void Reset();
		float X() const;

	private:
		float m_X = 0.0f;
	};
}
