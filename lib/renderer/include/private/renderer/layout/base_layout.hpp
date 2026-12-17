#pragma once

#include "renderer/context/context_wrapper.hpp"
#include "renderer/layout/attribute.hpp"
#include <cassert>
#include <core/struct/topology.hpp>
#include <initializer_list>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <util/math.hpp>
#include <util/types.hpp>
#include <vector>

namespace VTX::Renderer::Layout
{
	/**
	 * @brief Base layout struct to handle attribute buffers.
	 */
	template<typename E>
		requires std::is_enum_v<E>
	class BaseLayout
	{
	  public:
		/**
		 * @brief Construct with attributes.
		 */
		explicit BaseLayout( std::initializer_list<Attribute> p_attributes ) : _attributes { p_attributes } {}

		/**
		 * @brief Push a range.
		 */
		void add( const Desc::Handle p_handle, const Index & p_count )
		{
			if ( _ranges.contains( p_handle ) )
			{
				return;
			}

			_ranges[ p_handle ] = Core::Struct::IndexRange::fromFirstCount( _count, p_count );
			_count += p_count;
		}

		/**
		 * @brief Clear all registered ranges.
		 */
		void clear()
		{
			_ranges.clear();
			_count = 0;
		}

		/**
		 * @brief Resize whole layout.
		 */
		void resize( Context::ContextWrapper & p_context )
		{
			const Index capacity = _count == 0 ? 1 : _count;

			for ( const Attribute & attribute : _attributes )
			{
				const size_t bytes = Util::Math::alignUp<size_t>( capacity * Desc::sizeOf( attribute.type ), 4 );
				p_context.setBuffer<std::byte>( attribute.name, bytes );
			}
		}

		/**
		 * @brief Get offset.
		 */
		Index offset( const Desc::Handle p_handle ) const
		{
			assert( _ranges.contains( p_handle ) );

			return _ranges.find( p_handle )->second.getFirst();
		}

		/**
		 * @brief Get size.
		 */
		Index size( const Desc::Handle p_handle ) const
		{
			assert( _ranges.contains( p_handle ) );

			return _ranges.find( p_handle )->second.getCount();
		}

		/**
		 * @brief Upload data to GPU.
		 */
		template<E A, typename T>
		void upload( Context::ContextWrapper & p_context, const Desc::Handle p_handle, std::span<const T> p_data )
		{
			const size_t attribute = static_cast<size_t>( toUnderlying( A ) );

			assert( attribute < _attributes.size() );
			assert( sizeof( T ) == Desc::sizeOf( _attributes[ attribute ].type ) );
			assert( p_data.size() <= size( p_handle ) );

			p_context.setBuffer<T>( _attributes[ attribute ].name, p_data, offset( p_handle ) );
		}

		/**
		 * @brief Get attributes.
		 */
		const std::vector<Attribute> & attributes() const { return _attributes; }

	  private:
		/**
		 * @brief Attributes.
		 */
		std::vector<Attribute> _attributes;

		/**
		 * @brief Range to draw per system (global indexes).
		 */
		std::unordered_map<Desc::Handle, Core::Struct::IndexRange> _ranges;
		Index													   _count = 0;
	};
} // namespace VTX::Renderer::Layout
