#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace Engine
{
	/// Owns storage for a fixed number of T objects and constructs them in place on demand.
	/// Object storage is allocated once by the constructor; Create never grows it. Destroy
	/// calls the object's destructor and makes that slot available for reuse. Destroy rejects
	/// null, foreign, interior, and already-freed pointers with std::invalid_argument.
	///
	/// A zero-capacity pool is valid, but every Create call throws std::bad_alloc. Create also
	/// throws std::bad_alloc when every slot is live. If T's constructor throws, the reserved
	/// slot is returned to the pool before the exception is propagated. Any objects still live
	/// when the pool is destroyed are destroyed exactly once.
	template<typename T>
	class PoolAllocator
	{
		static_assert(std::is_nothrow_destructible_v<T>, "PoolAllocator requires a non-throwing destructor");

	public:
		explicit PoolAllocator(std::size_t capacity)
			: m_FreeSlots(capacity),
			  m_Live(capacity, false),
			  m_Storage(AllocateStorage(capacity))
		{
			for (std::size_t index = 0; index < capacity; ++index)
			{
				m_FreeSlots[index] = index;
			}
		}

		~PoolAllocator() noexcept
		{
			for (std::size_t index = 0; index < m_Live.size(); ++index)
			{
				if (m_Live[index])
				{
					ObjectAt(index)->~T();
				}
			}
			ReleaseStorage(m_Storage);
		}

		PoolAllocator(const PoolAllocator&) = delete;
		PoolAllocator& operator=(const PoolAllocator&) = delete;
		PoolAllocator(PoolAllocator&&) = delete;
		PoolAllocator& operator=(PoolAllocator&&) = delete;

		/// Constructs T in a free slot and returns its stable address. Throws std::bad_alloc
		/// if no slot is available. A throwing T constructor leaves the pool unchanged.
		template<typename... Args>
		T* Create(Args&&... args)
		{
			if (m_FreeSlots.empty())
			{
				throw std::bad_alloc();
			}

			const std::size_t index = m_FreeSlots.back();
			m_FreeSlots.pop_back();
			try
			{
				T* object = ::new (SlotAt(index)) T(std::forward<Args>(args)...);
				m_Live[index] = true;
				++m_Used;
				return object;
			}
			catch (...)
			{
				m_FreeSlots.push_back(index);
				throw;
			}
		}

		/// Destroys a live object created by this pool. Throws std::invalid_argument if
		/// object is null, does not point to the start of one of this pool's slots, or has
		/// already been destroyed.
		void Destroy(T* object)
		{
			const std::size_t index = IndexOfLiveObject(object);
			object->~T();
			m_Live[index] = false;
			--m_Used;
			m_FreeSlots.push_back(index);
		}

		std::size_t Capacity() const noexcept
		{
			return m_Live.size();
		}

		std::size_t Used() const noexcept
		{
			return m_Used;
		}

		std::size_t Available() const noexcept
		{
			return Capacity() - Used();
		}

	private:
		static void* AllocateStorage(std::size_t capacity)
		{
			if (capacity == 0)
			{
				return nullptr;
			}
			if (capacity > std::numeric_limits<std::size_t>::max() / sizeof(T))
			{
				throw std::bad_array_new_length();
			}
			if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
			{
				return ::operator new(capacity * sizeof(T), std::align_val_t(alignof(T)));
			}
			return ::operator new(capacity * sizeof(T));
		}

		static void ReleaseStorage(void* storage) noexcept
		{
			if (storage != nullptr)
			{
				if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
				{
					::operator delete(storage, std::align_val_t(alignof(T)));
				}
				else
				{
					::operator delete(storage);
				}
			}
		}

		void* SlotAt(std::size_t index) const noexcept
		{
			return static_cast<void*>(static_cast<std::byte*>(m_Storage) + index * sizeof(T));
		}

		T* ObjectAt(std::size_t index) const noexcept
		{
			return std::launder(static_cast<T*>(SlotAt(index)));
		}

		std::size_t IndexOfLiveObject(const T* object) const
		{
			if (object == nullptr || m_Storage == nullptr)
			{
				throw std::invalid_argument("PoolAllocator::Destroy requires a live object from this pool");
			}

			const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(object);
			const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(m_Storage);
			if (address < base)
			{
				throw std::invalid_argument("PoolAllocator::Destroy received a foreign pointer");
			}

			const std::uintptr_t offset = address - base;
			const std::size_t storageSize = Capacity() * sizeof(T);
			if (offset >= storageSize || offset % sizeof(T) != 0)
			{
				throw std::invalid_argument("PoolAllocator::Destroy received a foreign or interior pointer");
			}

			const std::size_t index = static_cast<std::size_t>(offset / sizeof(T));
			if (!m_Live[index])
			{
				throw std::invalid_argument("PoolAllocator::Destroy received an object that is not live");
			}
			return index;
		}

		std::vector<std::size_t> m_FreeSlots;
		std::vector<bool> m_Live;
		void* m_Storage = nullptr;
		std::size_t m_Used = 0;
	};
}
