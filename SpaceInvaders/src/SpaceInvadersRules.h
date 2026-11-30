#pragma once

#include "Engine/Core/Core.h"
#include "Engine/GameObject/GameObject.h"

#include <cstddef>
#include <vector>

namespace SpaceInvaders
{
	constexpr float ScreenWidth = 1280.0f;
	constexpr float ScreenHeight = 800.0f;
	constexpr Engine::Vector2 PlayerSize{ 72.0f, 42.0f };
	constexpr Engine::Vector2 PlayerStart{ (ScreenWidth - PlayerSize.X) * 0.5f, 724.0f };
	constexpr float PlayerSpeed = 430.0f;
	constexpr Engine::Vector2 InvaderSize{ 54.0f, 42.0f };
	constexpr Engine::Vector2 ProjectileSize{ 10.0f, 26.0f };
	constexpr float ProjectileSpeed = 680.0f;
	constexpr float FireCooldown = 0.30f;
	constexpr float FormationSpeed = 82.0f;
	constexpr float FormationDrop = 30.0f;
	constexpr float FormationLeftBound = 70.0f;
	constexpr float FormationRightBound = 1210.0f;
	constexpr float DangerLineY = 665.0f;
	constexpr std::size_t InvaderPoolCapacity = 48;
	constexpr std::size_t ProjectilePoolCapacity = 32;
	constexpr int DefaultRows = 3;
	constexpr int DefaultColumns = 9;

	struct FormationConfig
	{
		int Rows = DefaultRows;
		int Columns = DefaultColumns;
		Engine::Vector2 Start{ 230.0f, 126.0f };
		Engine::Vector2 Spacing{ 82.0f, 66.0f };
	};

	struct Invader
	{
		Invader(Engine::ObjectId id, Engine::Vector2 position, int row, int column)
			: Id(id), Position(position), Row(row), Column(column)
		{
		}

		Engine::ObjectId Id;
		Engine::Vector2 Position;
		Engine::Vector2 Size = InvaderSize;
		int Row;
		int Column;
	};

	struct Projectile
	{
		Projectile(Engine::ObjectId id, Engine::Vector2 position)
			: Id(id), Position(position)
		{
		}

		Engine::ObjectId Id;
		Engine::Vector2 Position;
		Engine::Vector2 Velocity{ 0.0f, -ProjectileSpeed };
		Engine::Vector2 Size = ProjectileSize;
	};

	bool Intersects(Engine::Vector2 aPosition, Engine::Vector2 aSize,
	                Engine::Vector2 bPosition, Engine::Vector2 bSize);

	/// Advances the formation as one unit. If a projected horizontal move would cross a
	/// side bound, all invaders drop once and direction reverses; no horizontal move occurs.
	bool AdvanceFormation(const std::vector<Invader*>& invaders, float deltaTime, float& direction);
	bool ReachedDangerLine(const std::vector<Invader*>& invaders);
}
