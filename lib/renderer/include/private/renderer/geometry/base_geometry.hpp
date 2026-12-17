#pragma once

#include "renderer/context/context_wrapper.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/resource_handler.hpp"
#include <core/struct/topology.hpp>
#include <cstdint>
#include <map>
#include <util/exceptions.hpp>
#include <util/logger.hpp>
#include <util/math/bitset.hpp>
#include <util/math/range_list.hpp>
#include <util/type_traits.hpp>
#include <util/types.hpp>

namespace VTX::Renderer::Geometry
{
	using Indice = uint32_t;

	/**
	 * @brief Base geometry struct to handle and build draw ranges.
	 */
	class BaseGeometry : public Desc::Geometry
	{
	  public:
		virtual ~BaseGeometry() = default;

		/**
		 * @brief Resize whole layout.
		 */
		virtual void resize( Context::ContextWrapper & p_context )
		{
			Index size = 0;
			for ( const auto & [ uid, data ] : _resources )
			{
				size += data.range.getCount();
			}

			if ( indiceBuffer )
			{
				p_context.setBuffer<Indice>( *indiceBuffer, size == 0 ? 1 : size );
			}
		}

		/**
		 * @brief Clear all geometry ranges and cached indices.
		 */
		virtual void clear() { clearRanges(); }

		void clearRanges()
		{
			_resources.clear();
			_size		= 0;
			_vertexSize = 0;
		}

		/**
		 * @brief Upload index buffer data.
		 */
		virtual void uploadIndexes( Context::ContextWrapper & p_context, const Desc::Handle p_handle )
		{
			if ( not indiceBuffer )
			{
				throw GraphicException( "Geometry has no index buffer" );
			}

			const auto it = _resources.find( p_handle );
			assert( it != _resources.end() );

			p_context.setBuffer<Indice>( *indiceBuffer, it->second.indices, it->second.range.first );
		}

		/**
		 * @brief Build GPU draw commands from the current ranges and masks.
		 */
		[[nodiscard]] std::vector<Desc::DrawIndirectRecord> toDrawIndirectCommands()
		{
			std::vector<Desc::DrawIndirectRecord> records( _resources.size() );

			std::ranges::transform(
				_resources,
				records.begin(),
				[]( const auto & p_entry )
				{
					const auto & [ uid, data ] = p_entry;

					return Desc::DrawIndirectRecord { Desc::DrawIndirectCommand {
														  data.range.getCount(), 1, data.range.getFirst(), 0 },
													  static_cast<uint32_t>( uid ) };
				}
			);
			_setBaseInstances( records );

			return records;
		}

		/**
		 * @brief Build GPU draw commands from the current ranges and masks for index pulling.
		 */
		[[nodiscard]] std::vector<Desc::DrawIndirectRecord> toIndexPullingDrawIndirectCommands()
		{
			assert( verticesPerIndex > 0 );

			std::vector<Desc::DrawIndirectRecord> records( _resources.size() );

			std::ranges::transform(
				_resources,
				records.begin(),
				[ this ]( const auto & p_entry )
				{
					const auto & [ uid, data ] = p_entry;

					return Desc::DrawIndirectRecord {
						Desc::DrawIndirectCommand { static_cast<uint32_t>( data.indices.size() ) * verticesPerIndex,
													1,
													data.range.getFirst() * verticesPerIndex,
													0 },
						static_cast<uint32_t>( uid ),
						data.vertexFirst
					};
				}
			);
			_setBaseInstances( records );

			return records;
		}

		/**
		 * @brief Build GPU draw indexed commands from the current ranges and masks.
		 */
		[[nodiscard]] std::vector<Desc::DrawIndexedIndirectRecord> toDrawIndexedIndirectCommands()
		{
			std::vector<Desc::DrawIndexedIndirectRecord> records( _resources.size() );

			std::ranges::transform(
				_resources,
				records.begin(),
				[]( const auto & p_entry )
				{
					const auto & [ uid, data ] = p_entry;

					return Desc::DrawIndexedIndirectRecord { Desc::DrawIndexedIndirectCommand {
																 static_cast<uint32_t>( data.indices.size() ),
																 1,
																 data.range.getFirst(),
																 static_cast<int32_t>( data.vertexFirst ),
																 0 },
															 static_cast<uint32_t>( uid ) };
				}
			);
			_setBaseInstances( records );

			return records;
		}

		Index size( const Desc::Handle p_handle ) const
		{
			const auto it = _resources.find( p_handle );
			assert( it != _resources.end() );
			return it->second.range.getCount();
		}

		Index offset( const Desc::Handle p_handle ) const
		{
			const auto it = _resources.find( p_handle );
			assert( it != _resources.end() );
			return it->second.range.getFirst();
		}

	  protected:
		/**
		 * @brief Data per system.
		 */
		struct Data
		{
			Core::Struct::IndexRange range;
			Index					 vertexFirst;
			Index					 vertexCount;
			std::vector<Indice>		 indices;
		};

		/**
		 * @brief Push a range.
		 */
		void _addRange( const Desc::Handle p_handle, const Index p_countIndices, const Index p_countVertex )
		{
			const size_t count = _size + p_countIndices;
			if ( count > TypeMax<Index> )
			{
				throw GraphicException( "Total geometry count exceeds maximum supported value." );
			}

			const Index countIndex = static_cast<Index>( count );
			[[maybe_unused]] const auto [ it, inserted ]
				= _resources.emplace(
				p_handle, Data { Core::Struct::IndexRange { _size, countIndex }, _vertexSize, p_countVertex }
			);
			assert( inserted );

			_size = countIndex;
			_vertexSize += p_countVertex;
		}

		void _removeRange( const Desc::Handle p_handle ) { _resources.erase( p_handle ); }

		/**
		 * @brief Access indices.
		 */
		std::vector<Indice> & _indices( const Desc::Handle p_handle )
		{
			const auto it = _resources.find( p_handle );
			assert( it != _resources.end() );

			return it->second.indices;
		}

		/**
		 * @brief Access per-system geometry resources from specialized geometries.
		 */
		const std::map<Desc::Handle, Data> & _data() const { return _resources; }

		bool _hasRange( const Desc::Handle p_handle ) const { return _resources.contains( p_handle ); }

	  private:
		/**
		 * @brief Resources.
		 */
		std::map<Desc::Handle, Data> _resources;

		/**
		 * @brief Current size to draw (before applying anything).
		 */
		Index _size		  = 0;
		Index _vertexSize = 0;

		/**
		 * @brief Set base instance for draw indirect commands.
		 */
		template<typename Record>
		static void _setBaseInstances( std::vector<Record> & p_records )
		{
			for ( size_t i = 0; i < p_records.size(); ++i )
			{
				p_records[ i ].command.baseInstance = static_cast<uint32_t>( i );
			}
		}
	};
} // namespace VTX::Renderer::Geometry
