#pragma once

#include "renderer/caches.hpp"
#include "renderer/context/context_wrapper.hpp"
#include <cassert>
#include <initializer_list>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <util/math.hpp>
#include <util/types.hpp>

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
		explicit BaseLayout( std::initializer_list<Desc::VertexAttribute> p_attributes ) :
			_vertexLayout { p_attributes }
		{
		}

		/**
		 * @brief Push a range.
		 */
		void add( const Desc::Handle p_handle, const Index & p_count )
		{
			if ( _ranges.contains( p_handle ) )
			{
				return;
			}

			_ranges[ p_handle ] = IndexRange::fromFirstCount( _count, p_count );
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

			for ( const Desc::VertexAttribute & attribute : _vertexLayout.attributes )
			{
				const size_t bytes = Util::Math::alignUp<size_t>( capacity * Desc::sizeOf( attribute.type ), 4 );
				p_context.setBuffer<std::byte>( { attribute.name }, bytes );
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

			assert( attribute < _vertexLayout.attributes.size() );
			assert( sizeof( T ) == Desc::sizeOf( _vertexLayout.attributes[ attribute ].type ) );
			assert( p_data.size() <= size( p_handle ) );

			p_context.setBuffer<T>( { _vertexLayout.attributes[ attribute ].name }, p_data, offset( p_handle ) );
		}

		/**
		 * @brief Get layout.
		 */
		const Desc::VertexLayout & vertexLayout() const { return _vertexLayout; }

	  private:
		/**
		 * @brief Vertex layout.
		 */
		Desc::VertexLayout _vertexLayout;

		/**
		 * @brief Range to draw per system (global indexes).
		 */
		std::unordered_map<Desc::Handle, IndexRange> _ranges;
		Index										 _count = 0;
	};
} // namespace VTX::Renderer::Layout
