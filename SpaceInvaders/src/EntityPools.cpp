#include "EntityPools.h"

#include <algorithm>
#include <new>
#include <stdexcept>

namespace SpaceInvaders
{
	InvaderField::InvaderField(std::size_t capacity)
		: m_Pool(capacity)
	{
		m_Live.reserve(capacity);
	}

	InvaderField::~InvaderField()
	{
		Clear();
	}

	void InvaderField::Populate(const FormationConfig& config)
	{
		if (config.Rows < 0 || config.Columns < 0 ||
		    static_cast<std::size_t>(config.Rows) * static_cast<std::size_t>(config.Columns) > Capacity())
		{
			throw std::invalid_argument("formation does not fit the invader pool");
		}

		Clear();
		for (int row = 0; row < config.Rows; ++row)
		{
			for (int column = 0; column < config.Columns; ++column)
			{
				const Engine::Vector2 position{
					config.Start.X + static_cast<float>(column) * config.Spacing.X,
					config.Start.Y + static_cast<float>(row) * config.Spacing.Y
				};
				m_Live.push_back(m_Pool.Create(m_NextId++, position, row, column));
			}
		}
	}

	void InvaderField::Clear()
	{
		for (Invader* invader : m_Live)
		{
			m_Pool.Destroy(invader);
		}
		m_Live.clear();
		m_NextId = 100;
	}

	bool InvaderField::Destroy(Engine::ObjectId id)
	{
		const auto found = std::find_if(m_Live.begin(), m_Live.end(), [id](const Invader* value)
		{
			return value->Id == id;
		});
		if (found == m_Live.end())
		{
			return false;
		}
		m_Pool.Destroy(*found);
		m_Live.erase(found);
		return true;
	}

	Invader* InvaderField::Find(Engine::ObjectId id) const
	{
		const auto found = std::find_if(m_Live.begin(), m_Live.end(), [id](const Invader* value)
		{
			return value->Id == id;
		});
		return found == m_Live.end() ? nullptr : *found;
	}

	const std::vector<Invader*>& InvaderField::Live() const noexcept { return m_Live; }
	std::size_t InvaderField::Used() const noexcept { return m_Pool.Used(); }
	std::size_t InvaderField::Capacity() const noexcept { return m_Pool.Capacity(); }

	ProjectileField::ProjectileField(std::size_t capacity)
		: m_Pool(capacity)
	{
		m_Live.reserve(capacity);
	}

	ProjectileField::~ProjectileField()
	{
		Clear();
	}

	bool ProjectileField::TrySpawn(Engine::Vector2 position)
	{
		try
		{
			m_Live.push_back(m_Pool.Create(m_NextId++, position));
			return true;
		}
		catch (const std::bad_alloc&)
		{
			return false;
		}
	}

	void ProjectileField::Update(float deltaTime)
	{
		if (deltaTime <= 0.0f)
		{
			return;
		}
		for (Projectile* projectile : m_Live)
		{
			projectile->Position.X += projectile->Velocity.X * deltaTime;
			projectile->Position.Y += projectile->Velocity.Y * deltaTime;
		}
	}

	void ProjectileField::RemoveOffscreen()
	{
		for (std::size_t index = 0; index < m_Live.size();)
		{
			Projectile* projectile = m_Live[index];
			if (projectile->Position.Y + projectile->Size.Y < 0.0f)
			{
				m_Pool.Destroy(projectile);
				m_Live.erase(m_Live.begin() + static_cast<std::ptrdiff_t>(index));
			}
			else
			{
				++index;
			}
		}
	}

	void ProjectileField::Clear()
	{
		for (Projectile* projectile : m_Live)
		{
			m_Pool.Destroy(projectile);
		}
		m_Live.clear();
		m_NextId = 1000;
	}

	bool ProjectileField::Destroy(Engine::ObjectId id)
	{
		const auto found = std::find_if(m_Live.begin(), m_Live.end(), [id](const Projectile* value)
		{
			return value->Id == id;
		});
		if (found == m_Live.end())
		{
			return false;
		}
		m_Pool.Destroy(*found);
		m_Live.erase(found);
		return true;
	}

	Projectile* ProjectileField::Find(Engine::ObjectId id) const
	{
		const auto found = std::find_if(m_Live.begin(), m_Live.end(), [id](const Projectile* value)
		{
			return value->Id == id;
		});
		return found == m_Live.end() ? nullptr : *found;
	}

	const std::vector<Projectile*>& ProjectileField::Live() const noexcept { return m_Live; }
	std::size_t ProjectileField::Used() const noexcept { return m_Pool.Used(); }
	std::size_t ProjectileField::Capacity() const noexcept { return m_Pool.Capacity(); }
}
