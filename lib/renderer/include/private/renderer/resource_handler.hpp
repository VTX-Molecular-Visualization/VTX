#pragma once

#include "renderer/descriptors.hpp"
#include <cassert>
#include <optional>
#include <ranges>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace VTX::Renderer
{
	/**
	 * @brief Handle-only resource pool.
	 * Resources are stored in place and contiguously, freed handles are reused.
	 */
	template<typename T>
	class ResourcePool
	{
	  public:
		/**
		 * @brief Resource and its handle, as returned by entries().
		 */
		struct Entry
		{
			Desc::Handle handle;
			const T &	 resource;
		};

		/**
		 * @brief Emplace a new resource, reusing a freed handle if any.
		 */
		template<typename... Args>
		Desc::Handle emplace( Args &&... p_args )
		{
			Desc::Handle handle = Desc::NO_HANDLE;
			if ( not _availables.empty() )
			{
				handle = _availables.back();
				_availables.pop_back();
			}
			else
			{
				handle = _endHandle();
				_resources.emplace_back();
			}

			replace( handle, std::forward<Args>( p_args )... );

			return handle;
		}

		/**
		 * @brief Construct a new resource in place of the one at a handle.
		 * The handle is freed if the construction throws.
		 */
		template<typename... Args>
		T & replace( const Desc::Handle p_handle, Args &&... p_args )
		{
			assert( p_handle < _resources.size() );

			try
			{
				return _resources[ p_handle ].emplace( std::forward<Args>( p_args )... );
			}
			catch ( ... )
			{
				_availables.push_back( p_handle );
				throw;
			}
		}

		/**
		 * @brief Erase a resource from handle.
		 */
		void erase( const Desc::Handle p_handle )
		{
			if ( not contains( p_handle ) )
			{
				return;
			}

			_resources[ p_handle ].reset();
			_availables.push_back( p_handle );
		}

		/**
		 * @brief Clear all resources.
		 */
		void clear() noexcept
		{
			_resources.clear();
			_availables.clear();
		}

		/**
		 * @brief Check if a resource exists for a handle.
		 */
		bool contains( const Desc::Handle p_handle ) const noexcept
		{ return p_handle < _resources.size() && _resources[ p_handle ].has_value(); }

		/**
		 * @brief Number of alive resources.
		 */
		size_t size() const noexcept { return _resources.size() - _availables.size(); }

		bool empty() const noexcept { return size() == 0; }

		/**
		 * @brief Access resource by handle.
		 */
		const T & get( const Desc::Handle p_handle ) const noexcept
		{
			assert( contains( p_handle ) );
			return *_resources[ p_handle ];
		}

		T & get( const Desc::Handle p_handle ) noexcept
		{
			assert( contains( p_handle ) );
			return *_resources[ p_handle ];
		}

		/**
		 * @brief Iterate over alive resources with their handles.
		 */
		auto entries() const
		{
			const auto isAlive = [ this ]( const Desc::Handle p_handle ) { return contains( p_handle ); };
			const auto toEntry
				= [ this ]( const Desc::Handle p_handle ) { return Entry { p_handle, get( p_handle ) }; };

			return std::views::iota( Desc::Handle { 0 }, _endHandle() ) | std::views::filter( isAlive )
				   | std::views::transform( toEntry );
		}

		/**
		 * @brief Convert the pool to a dense vector, with a default value for missing resources.
		 */
		template<typename U, typename F>
		std::vector<U> toHandleArray( const U & p_default, F && p_transform ) const
		{
			std::vector<U> dense( _resources.size(), p_default );
			for ( const Entry entry : entries() )
			{
				dense[ entry.handle ] = p_transform( entry.resource );
			}

			return dense;
		}

	  private:
		/**
		 * @brief Vector of resources, indexed by handle.
		 */
		std::vector<std::optional<T>> _resources;

		/**
		 * @brief Vector of freed handles, to be reused.
		 */
		std::vector<Desc::Handle> _availables;

		/**
		 * @brief Handle after the last resource.
		 */
		Desc::Handle _endHandle() const noexcept { return static_cast<Desc::Handle>( _resources.size() ); }
	};

	/**
	 * @brief Resource pool addressed by keys, with an optional descriptor per resource.
	 * Resources not validated between invalidate() and purge() are erased.
	 */
	template<typename T, typename K = Desc::Key, typename D = void>
	class ResourceHandler
	{
	  private:
		static constexpr bool HAS_DESCRIPTOR = not std::is_void_v<D>;

		using Descriptor = std::conditional_t<HAS_DESCRIPTOR, D, std::monostate>;

	  public:
		/**
		 * @brief Emplace a resource, in place of the previous one if the key exists.
		 */
		template<typename... Args>
		Desc::Handle emplace( const K & p_key, Args &&... p_args )
			requires( not HAS_DESCRIPTOR )
		{ return _emplace( p_key, Descriptor {}, std::forward<Args>( p_args )... ); }

		template<typename... Args>
		Desc::Handle emplace( const K & p_key, const Descriptor & p_descriptor, Args &&... p_args )
			requires HAS_DESCRIPTOR
		{ return _emplace( p_key, p_descriptor, std::forward<Args>( p_args )... ); }

		/**
		 * @brief Keep a resource alive through the next purge if it exists (and matches the descriptor).
		 */
		bool validate( const K & p_key )
			requires( not HAS_DESCRIPTOR )
		{ return _validate( p_key, Descriptor {} ); }

		bool validate( const K & p_key, const Descriptor & p_descriptor )
			requires HAS_DESCRIPTOR
		{ return _validate( p_key, p_descriptor ); }

		/**
		 * @brief Mark all resources as unused.
		 */
		void invalidate() noexcept
		{
			for ( Slot & slot : _slots )
			{
				slot.used = false;
			}
		}

		/**
		 * @brief Erase resources not validated since the last invalidate().
		 */
		void purge()
		{
			for ( Desc::Handle handle = 0; handle < static_cast<Desc::Handle>( _slots.size() ); ++handle )
			{
				if ( not _slots[ handle ].used )
				{
					erase( handle );
				}
			}
		}

		/**
		 * @brief Erase a resource from key or handle.
		 */
		void erase( const K & p_key )
		{
			const auto it = _entries.find( p_key );
			if ( it != _entries.end() )
			{
				erase( it->second.handle );
			}
		}

		void erase( const Desc::Handle p_handle )
		{
			if ( not _pool.contains( p_handle ) )
			{
				return;
			}

			_entries.erase( _slots[ p_handle ].key );
			_pool.erase( p_handle );
		}

		/**
		 * @brief Clear all resources.
		 */
		void clear() noexcept
		{
			_pool.clear();
			_entries.clear();
			_slots.clear();
		}

		/**
		 * @brief Check if a resource exists from key or handle.
		 */
		bool contains( const K & p_key ) const { return _entries.contains( p_key ); }

		bool contains( const Desc::Handle p_handle ) const noexcept { return _pool.contains( p_handle ); }

		/**
		 * @brief Access handle and descriptor by key.
		 */
		Desc::Handle handle( const K & p_key ) const { return _entry( p_key ).handle; }

		/**
		 * @brief Access descriptor by key.
		 */
		const Descriptor & descriptor( const K & p_key ) const
			requires HAS_DESCRIPTOR
		{ return _entry( p_key ).descriptor; }

		/**
		 * @brief Access resource by key or handle.
		 */
		const T & get( const K & p_key ) const { return _pool.get( handle( p_key ) ); }

		T & get( const K & p_key ) { return _pool.get( handle( p_key ) ); }

		const T & get( const Desc::Handle p_handle ) const noexcept { return _pool.get( p_handle ); }

		T & get( const Desc::Handle p_handle ) noexcept { return _pool.get( p_handle ); }

		const K & key( const Desc::Handle p_handle ) const noexcept
		{
			assert( contains( p_handle ) );
			return _slots[ p_handle ].key;
		}

		/**
		 * @brief Emptiness.
		 */
		bool empty() const noexcept { return _pool.empty(); }

		/**
		 * @brief Alive resources.
		 */
		auto entries() const { return _pool.entries(); }

		template<typename U, typename F>
		std::vector<U> toHandleArray( const U & p_default, F && p_transform ) const
		{ return _pool.toHandleArray( p_default, std::forward<F>( p_transform ) ); }

	  private:
		/**
		 * @brief Resource and its handle and descriptor, as returned by entries().
		 */
		struct Entry
		{
			Desc::Handle handle = Desc::NO_HANDLE;
			Descriptor	 descriptor {};
		};

		/**
		 * @brief Slot for a resource, with its key and usage state.
		 */
		struct Slot
		{
			K	 key {};
			bool used = false;
		};

		/**
		 * @brief The resource pool.
		 */
		ResourcePool<T> _pool;

		/**
		 * @brief Map of keys to resource entries.
		 */
		std::unordered_map<K, Entry> _entries;

		/**
		 * @brief Vector of slots, indexed by handle.
		 */
		std::vector<Slot> _slots;

		const Entry & _entry( const K & p_key ) const
		{
			const auto it = _entries.find( p_key );
			assert( it != _entries.end() );
			return it->second;
		}

		/**
		 *  @brief Emplace a resource, in place of the previous one if the key exists.
		 */
		template<typename... Args>
		Desc::Handle _emplace( const K & p_key, const Descriptor & p_descriptor, Args &&... p_args )
		{
			const auto it = _entries.find( p_key );
			if ( it != _entries.end() )
			{
				const Desc::Handle handle = it->second.handle;
				try
				{
					_pool.replace( handle, std::forward<Args>( p_args )... );
				}
				catch ( ... )
				{
					_entries.erase( it );
					throw;
				}

				it->second.descriptor = p_descriptor;
				_slots[ handle ].used = true;

				return handle;
			}

			const Desc::Handle handle = _pool.emplace( std::forward<Args>( p_args )... );
			if ( handle >= _slots.size() )
			{
				_slots.resize( handle + 1 );
			}

			_slots[ handle ] = Slot { p_key, true };
			_entries.emplace( p_key, Entry { handle, p_descriptor } );

			return handle;
		}

		/**
		 * @brief Validate a resource by key and descriptor.
		 */
		bool _validate( const K & p_key, const Descriptor & p_descriptor )
		{
			const auto it = _entries.find( p_key );
			if ( it == _entries.end() )
			{
				return false;
			}

			if constexpr ( HAS_DESCRIPTOR )
			{
				if ( Desc::hashDesc( p_descriptor ) != Desc::hashDesc( it->second.descriptor ) )
				{
					return false;
				}
			}

			_slots[ it->second.handle ].used = true;

			return true;
		}
	};
} // namespace VTX::Renderer
