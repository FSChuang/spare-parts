#pragma once

#include "Engine/GameObject/GameObject.h"
#include "Engine/Memory/PoolAllocator.h"

#include <cstddef>
#include <vector>

namespace PulseDash
{
	constexpr std::size_t ParticlePoolCapacity = 192;
	constexpr double TrailInterval = 0.045;

	struct Particle
	{
		Engine::Vector2 Position;
		Engine::Vector2 Velocity;
		float Lifetime;
		float MaxLifetime;
		float Size;
		Engine::Color Color;
		bool Foreground;
	};

	class ParticleSystem
	{
	public:
		explicit ParticleSystem(std::size_t capacity = ParticlePoolCapacity);
		~ParticleSystem();

		ParticleSystem(const ParticleSystem&) = delete;
		ParticleSystem& operator=(const ParticleSystem&) = delete;

		void BeginTrail(double logicalTime);
		void EmitTrail(Engine::Vector2 playerPosition, double logicalTime);
		std::size_t SpawnDeathBurst(Engine::Vector2 centre, std::size_t requestedCount = 28);
		void Update(float deltaTime);
		void Clear();

		std::size_t Capacity() const noexcept;
		std::size_t Used() const noexcept;
		const std::vector<Particle*>& LiveParticles() const;

	private:
		Particle* TryCreate(const Particle& particle);

		Engine::PoolAllocator<Particle> m_Pool;
		std::vector<Particle*> m_Live;
		double m_NextTrailTime = 0.0;
		std::size_t m_EmissionSequence = 0;
	};
}
