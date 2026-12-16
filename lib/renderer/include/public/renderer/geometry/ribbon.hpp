#pragma once

#include "base_geometry.hpp"
#include "renderer/caches.hpp"
#include <core/struct/topology.hpp>
#include <string_view>
#include <util/math.hpp>

namespace VTX::Renderer::Geometry
{

	class Ribbon : public BaseGeometry
	{
	  public:
		static constexpr std::string_view VERTEX_LAYOUT_RESIDUES	 = "Residues";
		static constexpr std::string_view GEOMETRY_RIBBONS			 = "Ribbons";
		static constexpr std::string_view INDEX_RIBBONS				 = "Index.Ribbons";
		static constexpr std::string_view INDIRECT_RIBBONS			 = "Indirect.Ribbons";
		static constexpr Desc::Binding	  BINDING_INDIRECT_RIBBONS	 = 10;
		static constexpr uint32_t		  VERTICES_PER_CONTROL_POINT = 12;

		Ribbon()
		{
			vertexLayout	 = Desc::Key { VERTEX_LAYOUT_RESIDUES };
			indiceBuffer	 = INDEX_RIBBONS;
			indirectBuffer	 = INDIRECT_RIBBONS;
			verticesPerIndex = VERTICES_PER_CONTROL_POINT;
		}

		void clear() override
		{
			BaseGeometry::clear();
			_construction.clear();
		}

		void removeConstruction( const Desc::Handle p_handle ) { _construction.erase( p_handle ); }

		struct Construction
		{
			bool isEmpty = false;

			struct Data
			{
				Index index;
				Index ca; // Carbon alpha.
				Index o;  // Oxygen.
			};

			std::vector<Data>				 residues;
			std::unordered_map<Index, Index> residueToIndices;
			std::unordered_map<Index, Index> residueToPositions;
			std::vector<Indice>				 indices;
		};

		bool built( const Desc::Handle p_handle ) const { return _hasRange( p_handle ); }

		bool empty( const Desc::Handle p_handle ) const
		{
			if ( not built( p_handle ) )
			{
				return true;
			}

			const auto it = _construction.find( p_handle );
			if ( it == _construction.end() )
			{
				return true;
			}

			return it->second.isEmpty;
		}

		const Construction & construction( const Desc::Handle p_handle ) const
		{
			assert( _construction.contains( p_handle ) );
			const auto it = _construction.find( p_handle );
			assert( it != _construction.end() );
			return it->second;
		}

		void registerSystem( const Desc::Handle p_handle, const Cache::System & p_data )
		{
			assert(
				p_data.data.residueUids->getCount() == p_data.data.topology->residueSecondaryStructureTypes.size()
			);
			assert( p_data.data.residueUids->getCount() == p_data.data.topology->residueFirstAtomIndexes.size() );
			assert( p_data.data.residueUids->getCount() == p_data.data.topology->residueAtomCounts.size() );
			assert(
				p_data.data.topology->chainFirstResidues.size() == p_data.data.topology->chainResidueCounts.size()
			);

			if ( const auto it = _construction.find( p_handle ); it != _construction.end() )
			{
				const Construction & cache = it->second;
				_addRange(
					p_handle, static_cast<Index>( cache.indices.size() ), static_cast<Index>( cache.residues.size() )
				);

				if ( not cache.isEmpty )
				{
					auto & indiceBuffer = _indices( p_handle );
					indiceBuffer		= cache.indices;
				}

				return;
			}

			Construction & cache = _construction[ p_handle ];

			if ( p_data.data.topology->residueSecondaryStructureTypes.empty() )
			{
				cache.isEmpty = true;
				_addRange( p_handle, 0, 0 );
				return;
			}

			std::vector<Construction::Data> &  residues			  = cache.residues;
			std::vector<Indice> &			   bufferIndices	  = cache.indices;
			std::unordered_map<Index, Index> & residueToIndices	  = cache.residueToIndices;
			std::unordered_map<Index, Index> & residueToPositions = cache.residueToPositions;

			for ( const Index chainIdx : p_data.data.topology->getChainRange() )
			{
				if ( p_data.data.topology->getChainResidueCount( chainIdx ) < 4 )
				{
					continue;
				}

				std::vector<Construction::Data> usedResidues;
				usedResidues.reserve( p_data.data.topology->getChainResidueCount( chainIdx ) );

				for ( const Index residueIdx : p_data.data.topology->getChainResidueRange( chainIdx ) )
				{
					const auto optCA = p_data.data.topology->findFirstAtomByName( residueIdx, "CA" );
					if ( not optCA )
					{
						continue;
					}

					const auto optO = p_data.data.topology->findFirstAtomByName( residueIdx, "O" );
					if ( not optO )
					{
						continue;
					}

					usedResidues.emplace_back( residueIdx, *optCA, *optO );
				}

				if ( usedResidues.size() < 4 )
				{
					continue;
				}

				const Index offset = static_cast<Index>( residues.size() );

				residueToIndices.emplace( usedResidues[ 0 ].index, static_cast<Index>( bufferIndices.size() ) );
				residueToPositions.emplace( usedResidues[ 0 ].index, offset );

				bufferIndices.emplace_back( offset );
				bufferIndices.emplace_back( offset );
				bufferIndices.emplace_back( offset + 1 );
				bufferIndices.emplace_back( offset + 2 );

				for ( Index i = 1; i < static_cast<Index>( usedResidues.size() ) - 2; ++i )
				{
					residueToIndices.emplace( usedResidues[ i ].index, static_cast<Index>( bufferIndices.size() ) );
					residueToPositions.emplace( usedResidues[ i ].index, offset + i );

					bufferIndices.emplace_back( offset + i - 1 );
					bufferIndices.emplace_back( offset + i );
					bufferIndices.emplace_back( offset + i + 1 );
					bufferIndices.emplace_back( offset + i + 2 );
				}

				residues.insert( residues.end(), usedResidues.begin(), usedResidues.end() );
			}

			assert( bufferIndices.size() % 4 == 0 );

			[[maybe_unused]] const Index segmentCount = static_cast<Index>( bufferIndices.size() / 4 );

			assert( segmentCount == static_cast<Index>( residueToIndices.size() ) );
			assert( segmentCount == static_cast<Index>( residueToPositions.size() ) );
			assert( static_cast<Index>( residues.size() ) >= segmentCount );

			cache.isEmpty = residues.empty();
			_addRange( p_handle, static_cast<Index>( bufferIndices.size() ), static_cast<Index>( residues.size() ) );

			if ( not cache.isEmpty )
			{
				auto & indiceBuffer = _indices( p_handle );
				indiceBuffer		= bufferIndices;
			}
		}

		void setVisibility( const Desc::Handle p_handle, const Util::Math::BitSet & p_visibility )
		{
			if ( not _hasRange( p_handle ) )
			{
				return;
			}

			const auto it = _construction.find( p_handle );
			if ( it == _construction.end() )
			{
				return;
			}

			const Construction & cache = it->second;

			if ( cache.isEmpty )
			{
				return;
			}

			auto & indiceBuffer = _indices( p_handle );
			indiceBuffer.clear();

			for ( const auto & data : cache.residues )
			{
				const Index ca = data.ca;

				if ( not p_visibility.test( ca ) )
				{
					continue;
				}

				const auto it = cache.residueToIndices.find( data.index );
				if ( it == cache.residueToIndices.end() )
				{
					continue;
				}

				const Index offset = it->second;
				indiceBuffer.emplace_back( cache.indices[ offset ] );
				indiceBuffer.emplace_back( cache.indices[ offset + 1 ] );
				indiceBuffer.emplace_back( cache.indices[ offset + 2 ] );
				indiceBuffer.emplace_back( cache.indices[ offset + 3 ] );
			}
		}

	  protected:
		std::map<Desc::Handle, Construction> _construction;
	};

} // namespace VTX::Renderer::Geometry
