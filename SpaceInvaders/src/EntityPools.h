#pragma once

#include "Engine/Memory/PoolAllocator.h"

#include "SpaceInvadersRules.h"

#include <cstddef>
#include <vector>

namespace SpaceInvaders
{
	class InvaderField
	{
	public:
		explicit InvaderField(std::size_t capacity = InvaderPoolCapacity);
		~InvaderField();

		void Populate(const FormationConfig& config);
		void Clear();
		bool Destroy(Engine::ObjectId id);
		Invader* Find(Engine::ObjectId id) const;

		const std::vector<Invader*>& Live() const noexcept;
		std::size_t Used() const noexcept;
		std::size_t Capacity() const noexcept;

	private:
		Engine::PoolAllocator<Invader> m_Pool;
		std::vector<Invader*> m_Live;
		Engine::ObjectId m_NextId = 100;
	};

	class ProjectileField
	{
	public:
		explicit ProjectileField(std::size_t capacity = ProjectilePoolCapacity);
		~ProjectileField();

		/// Cosmetic/resource exhaustion is non-fatal: false means the fixed pool was full.
		bool TrySpawn(Engine::Vector2 position);
		void Update(float deltaTime);
		void RemoveOffscreen();
		void Clear();
		bool Destroy(Engine::ObjectId id);
		Projectile* Find(Engine::ObjectId id) const;

		const std::vector<Projectile*>& Live() const noexcept;
		std::size_t Used() const noexcept;
		std::size_t Capacity() const noexcept;

	private:
		Engine::PoolAllocator<Projectile> m_Pool;
		std::vector<Projectile*> m_Live;
		Engine::ObjectId m_NextId = 1000;
	};
}
