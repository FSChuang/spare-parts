#include "ParticleSystem.h"

#include "PulseDashRules.h"

#include <algorithm>
#include <cmath>
#include <new>

namespace PulseDash
{
	namespace
	{
		constexpr float Pi = 3.14159265358979323846f;
		constexpr Engine::Color Cyan{ 30, 240, 255, 210 };
		constexpr Engine::Color Magenta{ 255, 30, 200, 230 };
	}

	ParticleSystem::ParticleSystem(std::size_t capacity)
		: m_Pool(capacity)
	{
		m_Live.reserve(capacity);
	}

	ParticleSystem::~ParticleSystem()
	{
		Clear();
	}

	void ParticleSystem::BeginTrail(double logicalTime)
	{
		m_NextTrailTime = logicalTime;
	}

	void ParticleSystem::EmitTrail(Engine::Vector2 playerPosition, double logicalTime)
	{
		if (logicalTime < m_NextTrailTime)
		{
			return;
		}
		m_NextTrailTime = logicalTime + TrailInterval;

		const float verticalOffset = static_cast<float>(static_cast<int>(m_EmissionSequence % 5) - 2) * 2.5f;
		++m_EmissionSequence;
		Particle particle{
			{ playerPosition.X + 4.0f, playerPosition.Y + PlayerSize * 0.5f + verticalOffset },
			{ -85.0f, verticalOffset * 2.0f },
			0.45f,
			0.45f,
			10.0f,
			(m_EmissionSequence % 2 == 0) ? Cyan : Magenta,
			false
		};
		TryCreate(particle);
	}

	std::size_t ParticleSystem::SpawnDeathBurst(Engine::Vector2 centre, std::size_t requestedCount)
	{
		std::size_t created = 0;
		for (std::size_t index = 0; index < requestedCount; ++index)
		{
			const float angle = 2.0f * Pi * static_cast<float>(index) /
			                    static_cast<float>(std::max<std::size_t>(requestedCount, 1));
			const float speed = 170.0f + 35.0f * static_cast<float>(index % 4);
			Particle particle{
				centre,
				{ std::cos(angle) * speed, std::sin(angle) * speed },
				0.65f,
				0.65f,
				8.0f + static_cast<float>(index % 3) * 3.0f,
				(index % 2 == 0) ? Cyan : Magenta,
				index % 3 == 0
			};
			if (TryCreate(particle) != nullptr)
			{
				++created;
			}
		}
		return created;
	}

	void ParticleSystem::Update(float deltaTime)
	{
		for (std::size_t index = 0; index < m_Live.size();)
		{
			Particle* particle = m_Live[index];
			particle->Position.X += particle->Velocity.X * deltaTime;
			particle->Position.Y += particle->Velocity.Y * deltaTime;
			particle->Velocity.Y += Gravity * 0.12f * deltaTime;
			particle->Lifetime -= deltaTime;

			if (particle->Lifetime <= 0.0f)
			{
				m_Pool.Destroy(particle);
				m_Live[index] = m_Live.back();
				m_Live.pop_back();
			}
			else
			{
				++index;
			}
		}
	}

	void ParticleSystem::Clear()
	{
		for (Particle* particle : m_Live)
		{
			m_Pool.Destroy(particle);
		}
		m_Live.clear();
	}

	std::size_t ParticleSystem::Capacity() const noexcept
	{
		return m_Pool.Capacity();
	}

	std::size_t ParticleSystem::Used() const noexcept
	{
		return m_Pool.Used();
	}

	const std::vector<Particle*>& ParticleSystem::LiveParticles() const
	{
		return m_Live;
	}

	Particle* ParticleSystem::TryCreate(const Particle& particle)
	{
		try
		{
			Particle* created = m_Pool.Create(particle);
			m_Live.push_back(created);
			return created;
		}
		catch (const std::bad_alloc&)
		{
			return nullptr;
		}
	}
}
