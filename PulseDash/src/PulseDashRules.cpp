#include "PulseDashRules.h"

#include <algorithm>
#include <cmath>

namespace PulseDash
{
	namespace
	{
		constexpr float SpikeSize = 48.0f;
		constexpr Engine::ObjectId FirstLevelObjectId = 1000;
		constexpr float QuarterTurn = 1.57079632679489661923f;

		void AddGround(std::vector<LevelObject>& level, Engine::ObjectId& nextId, float x, float width)
		{
			level.push_back({ nextId++, LevelObjectType::Block, { x, GroundY }, { width, GroundThickness } });
		}

		void AddBlock(std::vector<LevelObject>& level, Engine::ObjectId& nextId,
		              float x, float width, float height)
		{
			level.push_back({ nextId++, LevelObjectType::Block, { x, GroundY - height }, { width, height } });
		}

		void AddSpike(std::vector<LevelObject>& level, Engine::ObjectId& nextId, float x)
		{
			level.push_back({ nextId++, LevelObjectType::Spike, { x, GroundY - SpikeSize }, { SpikeSize, SpikeSize } });
		}

		void AddSpikeGroup(std::vector<LevelObject>& level, Engine::ObjectId& nextId, float x, int count)
		{
			for (int index = 0; index < count; ++index)
			{
				AddSpike(level, nextId, x + SpikeSize * static_cast<float>(index));
			}
		}
	}

	std::vector<LevelObject> BuildLevel()
	{
		std::vector<LevelObject> level;
		level.reserve(64);
		Engine::ObjectId nextId = FirstLevelObjectId;

		// Section 1: a continuous runway introduces single spikes, a pair, and low blocks.
		AddGround(level, nextId, 0.0f, 3800.0f);
		AddSpike(level, nextId, 900.0f);
		AddSpikeGroup(level, nextId, 1480.0f, 2);
		AddBlock(level, nextId, 2200.0f, 96.0f, 48.0f);
		AddSpike(level, nextId, 3000.0f);
		AddBlock(level, nextId, 3420.0f, 144.0f, 96.0f);

		// Section 2: alternating blocks and short, normal-jump gaps establish a rhythm.
		AddGround(level, nextId, 3800.0f, 1000.0f);
		AddGround(level, nextId, 4900.0f, 750.0f);
		AddGround(level, nextId, 5700.0f, 900.0f);
		AddGround(level, nextId, 6720.0f, 1280.0f);
		AddBlock(level, nextId, 4000.0f, 96.0f, 48.0f);
		AddBlock(level, nextId, 4250.0f, 144.0f, 96.0f);
		AddSpike(level, nextId, 4540.0f);
		AddBlock(level, nextId, 5050.0f, 144.0f, 96.0f);
		AddSpikeGroup(level, nextId, 5520.0f, 2);
		AddBlock(level, nextId, 6000.0f, 96.0f, 48.0f);
		AddSpike(level, nextId, 6400.0f);
		AddBlock(level, nextId, 7000.0f, 192.0f, 48.0f);
		AddSpike(level, nextId, 7460.0f);

		// Section 3: the bright pad launches across the widest gap, then returns to normal timing.
		AddGround(level, nextId, 8000.0f, 1000.0f);
		AddGround(level, nextId, 9230.0f, 1070.0f);
		AddGround(level, nextId, 10420.0f, 1580.0f);
		level.push_back({ nextId++, LevelObjectType::JumpPad, { 8720.0f, GroundY - 20.0f }, { 112.0f, 20.0f } });
		AddBlock(level, nextId, 9580.0f, 144.0f, 96.0f);
		AddSpikeGroup(level, nextId, 10000.0f, 2);
		AddBlock(level, nextId, 10800.0f, 192.0f, 48.0f);
		AddSpike(level, nextId, 11400.0f);

		// Section 4: denser but readable clusters, alternating heights, and two final gaps.
		AddGround(level, nextId, 12000.0f, 1200.0f);
		AddGround(level, nextId, 13310.0f, 1190.0f);
		AddGround(level, nextId, 14620.0f, 2780.0f);
		AddSpikeGroup(level, nextId, 12200.0f, 3);
		AddBlock(level, nextId, 12650.0f, 96.0f, 96.0f);
		AddSpike(level, nextId, 13020.0f);
		AddBlock(level, nextId, 13600.0f, 144.0f, 48.0f);
		AddSpikeGroup(level, nextId, 14020.0f, 2);
		AddBlock(level, nextId, 14900.0f, 96.0f, 48.0f);
		AddSpikeGroup(level, nextId, 15350.0f, 3);
		AddBlock(level, nextId, 15700.0f, 192.0f, 96.0f);
		AddSpikeGroup(level, nextId, 16120.0f, 2);

		level.push_back({ nextId++, LevelObjectType::Finish, { FinishX, GroundY - 200.0f }, { 96.0f, 200.0f } });
		level.push_back({ nextId++, LevelObjectType::DeathZone, { 0.0f, ScreenHeight }, { FinishX + 1000.0f, 300.0f } });
		return level;
	}

	const LevelObject* FindLevelObject(const std::vector<LevelObject>& level, Engine::ObjectId id)
	{
		auto found = std::find_if(level.begin(), level.end(), [id](const LevelObject& object) { return object.Id == id; });
		return found == level.end() ? nullptr : &*found;
	}

	bool RectsOverlap(Engine::Vector2 aPosition, Engine::Vector2 aSize,
	                  Engine::Vector2 bPosition, Engine::Vector2 bSize)
	{
		return aPosition.X < bPosition.X + bSize.X && aPosition.X + aSize.X > bPosition.X &&
		       aPosition.Y < bPosition.Y + bSize.Y && aPosition.Y + aSize.Y > bPosition.Y;
	}

	bool ObjectOverlapsRect(const Engine::GameObject& object, Engine::Vector2 position, Engine::Vector2 size)
	{
		return RectsOverlap(object.GetPosition(), object.GetSize(), position, size);
	}

	Engine::Vector2 SpikeHitboxPosition(const LevelObject& spike)
	{
		return { spike.Position.X + spike.Size.X * 0.22f, spike.Position.Y + spike.Size.Y * 0.30f };
	}

	Engine::Vector2 SpikeHitboxSize(const LevelObject& spike)
	{
		return { spike.Size.X * 0.56f, spike.Size.Y * 0.66f };
	}

	bool IsLandingContact(Engine::Vector2 previousPlayerPosition, const Engine::GameObject& player,
	                      const LevelObject& surface)
	{
		const Engine::Vector2 size = player.GetSize();
		const Engine::Vector2 current = player.GetPosition();
		const float previousBottom = previousPlayerPosition.Y + size.Y;
		const float currentBottom = current.Y + size.Y;
		const bool horizontalOverlap = current.X < surface.Position.X + surface.Size.X &&
		                               current.X + size.X > surface.Position.X;
		return horizontalOverlap && player.GetVelocity().Y >= 0.0f &&
		       previousBottom <= surface.Position.Y + 1.0f && currentBottom >= surface.Position.Y;
	}

	float CameraXForPlayer(float playerX)
	{
		return std::max(0.0f, playerX - CameraAnchorX);
	}

	float ProgressForPlayer(float playerX)
	{
		const float denominator = FinishX - StartPosition.X;
		return std::clamp((playerX - StartPosition.X) / denominator, 0.0f, 1.0f);
	}

	float SnapToQuarterTurn(float radians)
	{
		return std::round(radians / QuarterTurn) * QuarterTurn;
	}

	void HorizontalCamera::Update(float playerX)
	{
		m_X = CameraXForPlayer(playerX);
	}

	void HorizontalCamera::Reset()
	{
		m_X = 0.0f;
	}

	float HorizontalCamera::X() const
	{
		return m_X;
	}
}
