#include "renderer/geometry/ses.hpp"
#include "renderer/representation.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <util/constants.hpp>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <util/logger.hpp>
#include <util/math.hpp>
#include <utility>
#include <vector>
#ifdef VTX_CUDA_ENABLED
#include "renderer/geometry/ses_cuda.hpp"
#include "renderer/layout/atoms.hpp"
#endif

namespace VTX::Renderer::Geometry
{
	struct SES::SurfaceConstruction
	{
		enum class State : uint8_t
		{
			Empty,
			Written,
			Incalculable,
		};

		struct VisibilityData
		{
			std::vector<uint32_t>				 atomIds;
			std::vector<std::array<uint32_t, 2>> circleAtoms;
			std::vector<std::array<uint32_t, 2>> segmentAtoms;
			std::vector<std::array<int32_t, 4>>	 concaveAtoms;
		};

		Surface			   surface;
		State			   state			  = State::Empty;
		uint32_t		   rendererAtomOffset = 0;
		uint32_t		   atomNb			  = 0;
		uint32_t		   convexPatchNb	  = 0;
		uint32_t		   circlePatchNb	  = 0;
		uint32_t		   segmentPatchNb	  = 0;
		uint32_t		   probeNb			  = 0;
		uint32_t		   sectorNb			  = 0;
		uint32_t		   concavePatchNb	  = 0;
		float			   probeRadius		  = SES_PROBE_RADIUS_DEFAULT;
		E_SES_COMPUTE_MODE computeMode		  = SES_COMPUTE_MODE_DEFAULT;
		VisibilityData	   visibility;

		void markIncalculable() { state = State::Incalculable; }
	};

	namespace
	{
		constexpr double POOL_MARGIN = 1.5;

		uint32_t _withMargin( const uint32_t p_count )
		{
			const double capacity = std::ceil( double( p_count ) * POOL_MARGIN );
			return static_cast<uint32_t>( Util::Math::min( capacity, double( TypeMax<uint32_t> ) ) );
		}

		constexpr size_t _pool( const SES::E_POOL p_pool ) { return toUnderlying( p_pool ); }

		constexpr uint64_t MAX_POOL_BUFFER_SIZE = TypeMax<int32_t>;

		constexpr auto POOL_ELEMENT_SIZES = std::to_array<uint64_t>( {
			sizeof( Vec4f ),
			sizeof( std::array<uint32_t, 2> ),
			sizeof( std::array<uint32_t, 4> ),
			sizeof( Vec4f ) * SES::MAX_PROBE_NEIGHBOR_NB,
			sizeof( Vec4f ),
		} );
		static_assert( POOL_ELEMENT_SIZES.size() == toUnderlying( SES::E_POOL::COUNT ) );

		E_SES_COMPUTE_MODE _sesCategoryFlag( const Core::ChemDB::Category::TYPE p_category )
		{
			switch ( p_category )
			{
			case Core::ChemDB::Category::TYPE::POLYMER: return E_SES_COMPUTE_MODE::POLYMER;
			case Core::ChemDB::Category::TYPE::CARBOHYDRATE: return E_SES_COMPUTE_MODE::CARBOHYDRATE;
			case Core::ChemDB::Category::TYPE::LIGAND: return E_SES_COMPUTE_MODE::LIGAND;
			default: return E_SES_COMPUTE_MODE::OTHERS;
			}
		}

		size_t _sesCategoryIndex( const Core::ChemDB::Category::TYPE p_category )
		{
			switch ( _sesCategoryFlag( p_category ) )
			{
			case E_SES_COMPUTE_MODE::POLYMER: return 0;
			case E_SES_COMPUTE_MODE::CARBOHYDRATE: return 1;
			case E_SES_COMPUTE_MODE::LIGAND: return 2;
			case E_SES_COMPUTE_MODE::OTHERS: return 3;
			default: assert( false && "Invalid SES category." ); return 0;
			}
		}

		constexpr auto SES_CATEGORY_FLAGS = std::to_array<E_SES_COMPUTE_MODE>( {
			E_SES_COMPUTE_MODE::POLYMER,
			E_SES_COMPUTE_MODE::CARBOHYDRATE,
			E_SES_COMPUTE_MODE::LIGAND,
			E_SES_COMPUTE_MODE::OTHERS,
		} );

#ifdef VTX_CUDA_ENABLED

		constexpr auto SURFACE_BUFFERS = std::to_array<std::string_view>( {
			SES::BUFFER_ATOMS,
			SES::BUFFER_ATOM_IDS,
			SES::BUFFER_CONVEX_PATCH_ELEMENTS,
			SES::BUFFER_CIRCLE_PATCH_ATOMS,
			SES::BUFFER_SEGMENT_PATCH_IDS,
			SES::BUFFER_PROBES,
			SES::BUFFER_PROBE_ATOM_INDICES,
			SES::BUFFER_PROBE_NEIGHBORS,
			SES::BUFFER_SECTORS,
		} );

		std::array<Desc::Key, SURFACE_BUFFERS.size()> _surfaceBufferKeys()
		{
			std::array<Desc::Key, SURFACE_BUFFERS.size()> keys;
			std::ranges::transform(
				SURFACE_BUFFERS, keys.begin(), []( const std::string_view p_buffer ) { return Desc::Key { p_buffer }; }
			);
			return keys;
		}

		bool _unregisterCudaBuffers( Context::ContextWrapper & p_context, const std::span<const Desc::Key> p_buffers )
		{
			bool success = true;
			for ( const Desc::Key & buffer : p_buffers )
			{
				try
				{
					p_context.unregisterInteropBuffer( Context::E_INTEROP_API::CUDA, buffer );
				}
				catch ( const std::exception & p_e )
				{
					success = false;
					VTX_WARNING( "Can not release SES CUDA buffer '{}': {}", buffer, p_e.what() );
				}
			}
			return success;
		}

		SESDetail::CudaBufferView _view(
			const Context::InteropBufferMapping & p_mapping,
			const size_t						  p_offset,
			const size_t						  p_elementSize
		)
		{ return SESDetail::CudaBufferView { p_mapping.devicePtr, p_mapping.size, p_offset * p_elementSize }; }

		SESDetail::SesdfOutputBuffers _outputBuffers(
			std::span<const Context::InteropBufferMapping> p_mappings,
			const SES::PoolSizes &						   p_offsets
		)
		{
			assert( p_mappings.size() == SURFACE_BUFFERS.size() );

			const uint32_t atomOffset	  = p_offsets[ _pool( SES::E_POOL::ATOM ) ];
			const uint32_t circleOffset	  = p_offsets[ _pool( SES::E_POOL::CIRCLE ) ];
			const uint32_t segmentOffset  = p_offsets[ _pool( SES::E_POOL::SEGMENT ) ];
			const uint32_t probeOffset	  = p_offsets[ _pool( SES::E_POOL::PROBE ) ];
			const uint32_t sectorOffset	  = p_offsets[ _pool( SES::E_POOL::SECTOR ) ];
			const size_t   neighborOffset = size_t( probeOffset ) * SES::MAX_PROBE_NEIGHBOR_NB;

			SESDetail::SesdfOutputBuffers outputBuffers;
			outputBuffers.atoms				 = _view( p_mappings[ 0 ], atomOffset, sizeof( Vec4f ) );
			outputBuffers.atomIds			 = _view( p_mappings[ 1 ], atomOffset, sizeof( uint32_t ) );
			outputBuffers.convexPatches		 = _view( p_mappings[ 2 ], atomOffset, sizeof( SESDetail::UVec2 ) );
			outputBuffers.circlePatches		 = _view( p_mappings[ 3 ], circleOffset, sizeof( SESDetail::UVec2 ) );
			outputBuffers.segmentPatches	 = _view( p_mappings[ 4 ], segmentOffset, sizeof( SESDetail::UVec4 ) );
			outputBuffers.probes			 = _view( p_mappings[ 5 ], probeOffset, sizeof( Vec4f ) );
			outputBuffers.probeAtomIndices	 = _view( p_mappings[ 6 ], probeOffset, sizeof( SESDetail::IVec4 ) );
			outputBuffers.probeNeighbors	 = _view( p_mappings[ 7 ], neighborOffset, sizeof( Vec4f ) );
			outputBuffers.sectors			 = _view( p_mappings[ 8 ], sectorOffset, sizeof( Vec4f ) );
			outputBuffers.atomIndexOffset	 = atomOffset;
			outputBuffers.probeIndexOffset	 = probeOffset;
			outputBuffers.sectorIndexOffset	 = sectorOffset;
			outputBuffers.maxProbeNeighborNb = SES::MAX_PROBE_NEIGHBOR_NB;

			return outputBuffers;
		}
#endif

		bool _isSortedAtomVisible(
			const SES::SurfaceConstruction & p_construction,
			const uint32_t					 p_sortedAtom,
			const Util::Math::BitSet &		 p_visibility
		)
		{
			if ( p_sortedAtom >= p_construction.visibility.atomIds.size() )
			{
				return false;
			}

			const uint32_t rendererAtom = p_construction.visibility.atomIds[ p_sortedAtom ];
			if ( rendererAtom < p_construction.rendererAtomOffset )
			{
				return false;
			}

			const uint32_t atom = rendererAtom - p_construction.rendererAtomOffset;
			return atom < p_visibility.size() && p_visibility.test( atom );
		}

		template<typename Predicate>
		std::vector<Indice> _filterPatchIndices( const uint32_t p_count, const Predicate & p_predicate )
		{
			std::vector<Indice> indices;
			indices.reserve( p_count );

			for ( uint32_t i = 0; i < p_count; ++i )
			{
				if ( p_predicate( i ) )
				{
					indices.emplace_back( i );
				}
			}

			return indices;
		}
	} // namespace

	void SES::PatchGeometry::construct(
		const SurfaceID	   p_surface,
		const Desc::Handle p_system,
		const uint32_t	   p_offset,
		const uint32_t	   p_count
	)
	{
		std::vector<Indice> indices( p_count );
		std::iota( indices.begin(), indices.end(), 0 );
		_data.insert_or_assign( p_surface, Data { p_system, 0, 0, p_offset, p_count, std::move( indices ) } );
	}

	void SES::PatchGeometry::remove( const SurfaceID p_surface ) { _data.erase( p_surface ); }

	void SES::PatchGeometry::clear() { _data.clear(); }

	bool SES::PatchGeometry::contains( const SurfaceID p_surface ) const { return _data.contains( p_surface ); }

	void SES::PatchGeometry::setVisibility( const SurfaceID p_surface, const bool p_visible )
	{
		const auto it = _data.find( p_surface );
		assert( it != _data.end() );

		Data & data = it->second;
		data.indices.clear();

		if ( not p_visible )
		{
			return;
		}

		data.indices.resize( data.count );
		std::iota( data.indices.begin(), data.indices.end(), 0 );
	}

	void SES::PatchGeometry::setIndices( const SurfaceID p_surface, std::vector<Indice> p_indices )
	{
		const auto it = _data.find( p_surface );
		assert( it != _data.end() );
		it->second.indices = std::move( p_indices );
	}

	void SES::PatchGeometry::setRepresentation(
		const SurfaceID			  p_surface,
		const RepresentationIndex p_representation,
		const RepresentationIndex p_opacityRepresentation
	)
	{
		const auto it = _data.find( p_surface );
		assert( it != _data.end() );
		it->second.representation		 = p_representation;
		it->second.opacityRepresentation = p_opacityRepresentation;
	}

	void SES::PatchGeometry::resize( Context::ContextWrapper & p_context, const uint32_t p_capacity ) const
	{
		if ( not indiceBuffer )
		{
			throw GraphicException( "Geometry has no index buffer" );
		}

		p_context.setBuffer<Indice>( *indiceBuffer, Util::Math::max( 1u, p_capacity ) );
	}

	void SES::PatchGeometry::uploadIndexes( Context::ContextWrapper & p_context, const SurfaceID p_surface ) const
	{
		if ( not indiceBuffer )
		{
			throw GraphicException( "Geometry has no index buffer" );
		}

		const auto it = _data.find( p_surface );
		assert( it != _data.end() );

		const Data & data = it->second;
		if ( data.indices.empty() )
		{
			return;
		}

		std::vector<Indice> indices( data.indices.size() );
		std::ranges::transform(
			data.indices, indices.begin(), [ & ]( const Indice p_index ) { return data.offset + p_index; }
		);
		p_context.setBuffer<Indice>( *indiceBuffer, indices, data.offset );
	}

	std::vector<Desc::DrawIndirectRecord> SES::PatchGeometry::toIndexPullingDrawIndirectCommands() const
	{
		assert( verticesPerIndex > 0 );

		std::vector<Desc::DrawIndirectRecord> records;
		records.reserve( _data.size() );

		for ( const auto & [ surface, data ] : _data )
		{
			if ( data.indices.empty() )
			{
				continue;
			}

			const uint32_t vertexCount	= static_cast<uint32_t>( data.indices.size() ) * verticesPerIndex;
			const uint32_t baseInstance = static_cast<uint32_t>( records.size() );
			records.emplace_back(
				Desc::DrawIndirectRecord {
					Desc::DrawIndirectCommand { vertexCount, 1, data.offset * verticesPerIndex, baseInstance },
					static_cast<uint32_t>( data.system ),
					0,
					static_cast<uint32_t>( data.representation ),
					static_cast<uint32_t>( data.opacityRepresentation ) }
			);
		}

		return records;
	}

	SES::SES()
	{
		convexPatches.indiceBuffer	   = INDEX_CONVEX_PATCHES;
		convexPatches.indirectBuffer   = INDIRECT_CONVEX_PATCHES;
		convexPatches.verticesPerIndex = VERTICES_PER_PATCH;

		circlePatches.indiceBuffer	   = INDEX_CIRCLE_PATCHES;
		circlePatches.indirectBuffer   = INDIRECT_CIRCLE_PATCHES;
		circlePatches.verticesPerIndex = VERTICES_PER_PATCH;

		segmentPatches.indiceBuffer		= INDEX_SEGMENT_PATCHES;
		segmentPatches.indirectBuffer	= INDIRECT_SEGMENT_PATCHES;
		segmentPatches.verticesPerIndex = VERTICES_PER_PATCH;

		concavePatches.indiceBuffer		= INDEX_CONCAVE_PATCHES;
		concavePatches.indirectBuffer	= INDIRECT_CONCAVE_PATCHES;
		concavePatches.verticesPerIndex = VERTICES_PER_PATCH;
	}

	SES::~SES() = default;

	void SES::construct(
		Context::ContextWrapper &	   p_context,
		const Desc::Handle			   p_handle,
		const Core::Struct::Topology & p_topology,
		std::span<const Vec3f>		   p_positions,
		const uint32_t				   p_inputAtomOffset,
		const float					   p_probeRadius,
		const E_SES_COMPUTE_MODE	   p_computeMode
	)
	{
		std::array<std::vector<Index>, SES_CATEGORY_FLAGS.size()> atomsByCategory;
		std::vector<Index>										  mixedAtoms;
		const Core::Struct::Topology &							  topology = p_topology;
		const bool isMixed = Util::Enum::hasAnyBit( p_computeMode, E_SES_COMPUTE_MODE::MIXED );

		for ( size_t category = 0; category < topology.categoryResidues.size(); ++category )
		{
			const Core::ChemDB::Category::TYPE categoryType = Core::ChemDB::Category::TYPE( category );
			const E_SES_COMPUTE_MODE		   flag			= _sesCategoryFlag( categoryType );
			if ( not Util::Enum::hasAnyBit( p_computeMode, flag ) )
			{
				continue;
			}

			for ( const Index residue : topology.categoryResidues[ category ] )
			{
				for ( const Index atom : topology.getResidueAtomRange( residue ) )
				{
					if ( isMixed )
					{
						mixedAtoms.emplace_back( atom );
					}
					else
					{
						atomsByCategory[ _sesCategoryIndex( categoryType ) ].emplace_back( atom );
					}
				}
			}
		}

		std::erase_if(
			_allocations,
			[ & ]( const auto & p_entry )
			{
				const SurfaceKey & key = p_entry.first;
				if ( key.system != p_handle )
				{
					return false;
				}

				if ( isMixed )
				{
					return key.scope != p_computeMode || mixedAtoms.empty();
				}

				return key.scope != SES_CATEGORY_FLAGS[ key.index ] || atomsByCategory[ key.index ].empty();
			}
		);

		if ( isMixed )
		{
			if ( mixedAtoms.empty() )
			{
				return;
			}

			const Surface surface = _getOrCreateSurface( SurfaceKey { p_handle, p_computeMode, 0 } );
			_constructSurface(
				p_context, p_topology, p_positions, p_inputAtomOffset, p_probeRadius, p_computeMode, surface, mixedAtoms
			);
			return;
		}

		for ( size_t category = 0; category < atomsByCategory.size(); ++category )
		{
			if ( atomsByCategory[ category ].empty() )
			{
				continue;
			}

			const Surface surface = _getOrCreateSurface(
				SurfaceKey { p_handle, SES_CATEGORY_FLAGS[ category ], static_cast<uint32_t>( category ) }
			);
			// VTX_DEBUG(
			// 	"SES category construction: {} surface={} atoms={} system={}",
			// 	Util::Enum::enumName( SES_CATEGORY_FLAGS[ category ] ),
			// 	surface.id,
			// 	atomsByCategory[ category ].size(),
			// 	p_handle
			// );
			_constructSurface(
				p_context,
				p_topology,
				p_positions,
				p_inputAtomOffset,
				p_probeRadius,
				p_computeMode,
				surface,
				atomsByCategory[ category ]
			);
		}
	}

	void SES::_constructSurface(
		Context::ContextWrapper &	   p_context,
		const Core::Struct::Topology & p_topology,
		std::span<const Vec3f>		   p_positions,
		const uint32_t				   p_inputAtomOffset,
		const float					   p_probeRadius,
		const E_SES_COMPUTE_MODE	   p_computeMode,
		const Surface &				   p_surface,
		std::span<const Index>		   p_atomIndices
	)
	{
		auto construction				 = std::make_unique<SurfaceConstruction>();
		construction->surface			 = p_surface;
		construction->rendererAtomOffset = p_inputAtomOffset;
		construction->probeRadius		 = p_probeRadius;
		construction->computeMode		 = p_computeMode;

		PoolSizes offsets {};

		// TEMP BYPASS.
		constexpr bool bypassSES = false;
		if constexpr ( bypassSES )
		{
			_constructEmptyRanges( construction->surface );
			const SurfaceID surfaceID = construction->surface.id;
			_constructions.emplace( surfaceID, std::move( construction ) );
			return;
		}

		const Index topologyAtomCount = p_topology.getAtomCount();
		const Index atomCount = p_atomIndices.empty() ? topologyAtomCount : static_cast<Index>( p_atomIndices.size() );
		if ( topologyAtomCount != 0 && p_positions.size() != topologyAtomCount )
		{
			construction->markIncalculable();
			VTX_WARNING(
				"Can not build SES: atom count ({}) and position count ({}) mismatch.",
				topologyAtomCount,
				p_positions.size()
			);
		}
		else if ( atomCount != 0 )
		{
#ifdef VTX_CUDA_ENABLED
			if ( not p_context.isInteropAvailable( Context::E_INTEROP_API::CUDA ) )
			{
				construction->markIncalculable();
				VTX_WARNING( "Can not build SES: CUDA graphics interop is not available." );
			}
			else
			{
				std::vector<Context::InteropBufferMapping> mappings;

				try
				{
					const auto inputBuffers = std::to_array<Desc::Key>( {
						Desc::Key { Layout::Atoms::ATOMS_POSITIONS },
						Desc::Key { Layout::Atoms::ATOMS_SYMBOLS },
					} );
					mappings				= p_context.mapInteropBuffers( Context::E_INTEROP_API::CUDA, inputBuffers );
					assert( mappings.size() == inputBuffers.size() );

					SESDetail::SesdfInputBuffers inputs;
					inputs.positions		  = { mappings[ 0 ].devicePtr, mappings[ 0 ].size, 0 };
					inputs.symbols			  = { mappings[ 1 ].devicePtr, mappings[ 1 ].size, 0 };
					inputs.atomOffset		  = p_inputAtomOffset;
					inputs.rendererAtomOffset = construction->rendererAtomOffset;
					inputs.atomNb			  = static_cast<uint32_t>( atomCount );

					SESDetail::CudaBuildResult result;
					if ( p_atomIndices.empty() )
					{
						result
							= SESDetail::buildCudaConstructionFromRendererBuffers( inputs, p_positions, p_probeRadius );
					}
					else
					{
						result = SESDetail::buildCudaConstructionFromRendererBuffers(
							inputs, p_positions, p_atomIndices, p_probeRadius
						);
					}

					p_context.unmapInteropBuffers( Context::E_INTEROP_API::CUDA, mappings );
					mappings.clear();

					if ( result.construction == nullptr )
					{
						construction->markIncalculable();
					}
					else
					{
						const std::vector<uint32_t> sortedAtoms
							= SESDetail::readSortedAtomIndices( *result.construction );
						construction->visibility.atomIds.resize( sortedAtoms.size() );
						for ( size_t i = 0; i < sortedAtoms.size(); ++i )
						{
							const uint32_t atom = p_atomIndices.empty()
													  ? sortedAtoms[ i ]
													  : static_cast<uint32_t>( p_atomIndices[ sortedAtoms[ i ] ] );
							construction->visibility.atomIds[ i ] = construction->rendererAtomOffset + atom;
						}

						SESDetail::SesdfVisibilityData visibilityData;
						SESDetail::readConstructionVisibilityData( *result.construction, visibilityData );
						construction->visibility.circleAtoms  = std::move( visibilityData.circleAtoms );
						construction->visibility.segmentAtoms = std::move( visibilityData.segmentAtoms );
						construction->visibility.concaveAtoms = std::move( visibilityData.concaveAtoms );
						construction->atomNb				  = result.atomNb;
						construction->convexPatchNb			  = result.convexPatchNb;
						construction->circlePatchNb			  = result.circlePatchNb;
						construction->segmentPatchNb		  = result.segmentPatchNb;
						construction->probeNb				  = result.probeNb;
						construction->sectorNb				  = result.sectorNb;
						construction->concavePatchNb		  = result.concavePatchNb;

						PoolSizes counts {};
						counts[ _pool( E_POOL::ATOM ) ]	   = Util::Math::max( result.atomNb, result.convexPatchNb );
						counts[ _pool( E_POOL::CIRCLE ) ]  = result.circlePatchNb;
						counts[ _pool( E_POOL::SEGMENT ) ] = result.segmentPatchNb;
						counts[ _pool( E_POOL::PROBE ) ]   = Util::Math::max( result.probeNb, result.concavePatchNb );
						counts[ _pool( E_POOL::SECTOR ) ]  = result.sectorNb;

						const SurfaceKey key { p_surface.system, p_surface.scope, p_surface.index };
						Allocation &	 allocation = _allocate( p_context, key, counts );
						offsets						= allocation.offsets;

						const auto surfaceBuffers = _surfaceBufferKeys();
						mappings = p_context.mapInteropBuffers( Context::E_INTEROP_API::CUDA, surfaceBuffers );
						SESDetail::writeCudaConstruction( *result.construction, _outputBuffers( mappings, offsets ) );
						p_context.unmapInteropBuffers( Context::E_INTEROP_API::CUDA, mappings );
						mappings.clear();

						allocation.written	= true;
						construction->state = SurfaceConstruction::State::Written;
					}
				}
				catch ( const std::exception & p_e )
				{
					construction->markIncalculable();
					VTX_WARNING( "Can not build SES for system: {}", p_e.what() );
				}
				catch ( ... )
				{
					construction->markIncalculable();
					VTX_WARNING( "Can not build SES for system: unknown error" );
				}

				bool released = true;
				if ( not mappings.empty() )
				{
					try
					{
						p_context.unmapInteropBuffers( Context::E_INTEROP_API::CUDA, mappings );
					}
					catch ( const std::exception & p_e )
					{
						released = false;
						VTX_WARNING( "Can not unmap SES CUDA buffers: {}", p_e.what() );
					}
				}
				released = _unregisterCudaInputSourceBuffers( p_context ) && released;
				released = _unregisterCudaSurfaceBuffers( p_context ) && released;
				SESDetail::releaseCachedCudaMemory();

				if ( not released )
				{
					construction->markIncalculable();
				}
			}
#else
			construction->markIncalculable();
			VTX_ERROR( "Can not build SES: VTX was built without CUDA support." );
#endif
		}

		if ( construction->state == SurfaceConstruction::State::Written )
		{
			const Surface & surface = construction->surface;
			convexPatches.construct(
				surface.id, surface.system, offsets[ _pool( E_POOL::ATOM ) ], construction->convexPatchNb
			);
			circlePatches.construct(
				surface.id, surface.system, offsets[ _pool( E_POOL::CIRCLE ) ], construction->circlePatchNb
			);
			segmentPatches.construct(
				surface.id, surface.system, offsets[ _pool( E_POOL::SEGMENT ) ], construction->segmentPatchNb
			);
			concavePatches.construct(
				surface.id, surface.system, offsets[ _pool( E_POOL::PROBE ) ], construction->concavePatchNb
			);
		}
		else
		{
			_allocations.erase( SurfaceKey { p_surface.system, p_surface.scope, p_surface.index } );
			_constructEmptyRanges( construction->surface );
		}

		const SurfaceID surfaceID = construction->surface.id;
		_constructions.emplace( surfaceID, std::move( construction ) );
	}

	SES::Allocation & SES::_allocate(
		Context::ContextWrapper & p_context,
		const SurfaceKey &		  p_key,
		const PoolSizes &		  p_counts
	)
	{
		Allocation & allocation = _allocations[ p_key ];
		allocation.counts		= p_counts;
		allocation.written		= false;

		PoolSizes offsets	 = allocation.offsets;
		PoolSizes capacities = allocation.capacities;
		PoolSizes ends		 = _poolEnds;

		for ( size_t pool = 0; pool < p_counts.size(); ++pool )
		{
			if ( capacities[ pool ] >= p_counts[ pool ] )
			{
				continue;
			}

			const uint32_t available = _poolCapacities[ pool ] - ends[ pool ];
			if ( available < p_counts[ pool ] )
			{
				_reallocatePools( p_context, p_key );
				return allocation;
			}

			offsets[ pool ]	   = ends[ pool ];
			capacities[ pool ] = Util::Math::min( _withMargin( p_counts[ pool ] ), available );
			ends[ pool ] += capacities[ pool ];
		}

		allocation.offsets	  = offsets;
		allocation.capacities = capacities;
		_poolEnds			  = ends;

		return allocation;
	}

	void SES::_reallocatePools( Context::ContextWrapper & p_context, const SurfaceKey & p_key )
	{
		const auto current = _allocations.find( p_key );
		assert( current != _allocations.end() );

		std::array<uint64_t, toUnderlying( E_POOL::COUNT )> capacities {};
		for ( const auto & [ key, allocation ] : _allocations )
		{
			for ( size_t pool = 0; pool < capacities.size(); ++pool )
			{
				capacities[ pool ] += _withMargin( allocation.counts[ pool ] );
			}
		}

		for ( size_t pool = 0; pool < capacities.size(); ++pool )
		{
			if ( capacities[ pool ] * POOL_ELEMENT_SIZES[ pool ] > MAX_POOL_BUFFER_SIZE )
			{
				if ( std::ranges::find( _rejectedSystems, p_key.system ) == _rejectedSystems.end() )
				{
					_rejectedSystems.emplace_back( p_key.system );
				}

				_allocations.erase( current );
				throw GraphicException( "SES shared buffers would exceed {} bytes", MAX_POOL_BUFFER_SIZE );
			}
		}

		for ( auto it = _allocations.begin(); it != _allocations.end(); ++it )
		{
			Allocation & allocation = it->second;
			if ( it != current && allocation.written
				 && std::ranges::find( _lostSystems, it->first.system ) == _lostSystems.end() )
			{
				_lostSystems.emplace_back( it->first.system );
			}

			allocation.offsets	  = {};
			allocation.capacities = {};
			allocation.written	  = false;
		}

		Allocation & allocation = current->second;
		for ( size_t pool = 0; pool < capacities.size(); ++pool )
		{
			_poolCapacities[ pool ]		  = Util::Math::max( 1u, static_cast<uint32_t>( capacities[ pool ] ) );
			allocation.capacities[ pool ] = _withMargin( allocation.counts[ pool ] );
			_poolEnds[ pool ]			  = allocation.capacities[ pool ];
		}

		try
		{
			_allocatePoolBuffers( p_context );
		}
		catch ( ... )
		{
			_poolCapacities = {};
			_poolEnds		= {};
			_allocations.erase( current );
			throw;
		}
	}

	void SES::_allocatePoolBuffers( Context::ContextWrapper & p_context ) const
	{
		const uint32_t atomNb	 = _poolCapacities[ _pool( E_POOL::ATOM ) ];
		const uint32_t circleNb	 = _poolCapacities[ _pool( E_POOL::CIRCLE ) ];
		const uint32_t segmentNb = _poolCapacities[ _pool( E_POOL::SEGMENT ) ];
		const uint32_t probeNb	 = _poolCapacities[ _pool( E_POOL::PROBE ) ];
		const uint32_t sectorNb	 = _poolCapacities[ _pool( E_POOL::SECTOR ) ];

		p_context.setBuffer<Vec4f>( Desc::Key { BUFFER_ATOMS }, atomNb );
		p_context.setBuffer<uint32_t>( Desc::Key { BUFFER_ATOM_IDS }, atomNb );
		p_context.setBuffer<std::array<uint32_t, 2>>( Desc::Key { BUFFER_CONVEX_PATCH_ELEMENTS }, atomNb );
		p_context.setBuffer<std::array<uint32_t, 2>>( Desc::Key { BUFFER_CIRCLE_PATCH_ATOMS }, circleNb );
		p_context.setBuffer<std::array<uint32_t, 4>>( Desc::Key { BUFFER_SEGMENT_PATCH_IDS }, segmentNb );
		p_context.setBuffer<Vec4f>( Desc::Key { BUFFER_PROBES }, probeNb );
		p_context.setBuffer<std::array<int32_t, 4>>( Desc::Key { BUFFER_PROBE_ATOM_INDICES }, probeNb );
		p_context.setBuffer<Vec4f>( Desc::Key { BUFFER_PROBE_NEIGHBORS }, size_t( probeNb ) * MAX_PROBE_NEIGHBOR_NB );
		p_context.setBuffer<Vec4f>( Desc::Key { BUFFER_SECTORS }, sectorNb );
	}

	void SES::resize( Context::ContextWrapper & p_context )
	{
		convexPatches.resize( p_context, _poolCapacities[ _pool( E_POOL::ATOM ) ] );
		circlePatches.resize( p_context, _poolCapacities[ _pool( E_POOL::CIRCLE ) ] );
		segmentPatches.resize( p_context, _poolCapacities[ _pool( E_POOL::SEGMENT ) ] );
		concavePatches.resize( p_context, _poolCapacities[ _pool( E_POOL::PROBE ) ] );
	}

	void SES::clear()
	{
		convexPatches.clear();
		circlePatches.clear();
		segmentPatches.clear();
		concavePatches.clear();

		_constructions.clear();
		_surfaces.clear();
		_allocations.clear();
		_poolCapacities = {};
		_poolEnds		= {};
		_lostSystems.clear();
		_rejectedSystems.clear();
	}

	void SES::remove( const Desc::Handle p_handle )
	{
		_removeSurfaces( p_handle );
		const size_t released
			= std::erase_if( _allocations, [ & ]( const auto & p_entry ) { return p_entry.first.system == p_handle; } );
		std::erase( _lostSystems, p_handle );
		std::erase( _rejectedSystems, p_handle );

		if ( released == 0 )
		{
			return;
		}

		for ( const Desc::Handle system : _rejectedSystems )
		{
			if ( std::ranges::find( _lostSystems, system ) == _lostSystems.end() )
			{
				_lostSystems.emplace_back( system );
			}
		}
		_rejectedSystems.clear();
	}

	void SES::invalidateForRecompute( const Desc::Handle p_handle ) { _removeSurfaces( p_handle ); }

	std::vector<Desc::Handle> SES::takeLostSystems() { return std::exchange( _lostSystems, {} ); }

	void SES::_removeSurfaces( const Desc::Handle p_handle )
	{
		const auto it = _surfaces.bySystem.find( p_handle );
		if ( it == _surfaces.bySystem.end() )
		{
			return;
		}

		for ( const SurfaceID surface : it->second )
		{
			convexPatches.remove( surface );
			circlePatches.remove( surface );
			segmentPatches.remove( surface );
			concavePatches.remove( surface );
			_constructions.erase( surface );
		}

		for ( auto surfaceIt = _surfaces.ids.begin(); surfaceIt != _surfaces.ids.end(); )
		{
			if ( surfaceIt->first.system == p_handle )
			{
				surfaceIt = _surfaces.ids.erase( surfaceIt );
			}
			else
			{
				++surfaceIt;
			}
		}

		_surfaces.bySystem.erase( it );
	}

	void SES::uploadIndexes( Context::ContextWrapper & p_context, const Desc::Handle p_handle )
	{
		const auto it = _surfaces.bySystem.find( p_handle );
		if ( it == _surfaces.bySystem.end() )
		{
			return;
		}

		for ( const SurfaceID surface : it->second )
		{
			if ( not _hasPatches( surface ) )
			{
				continue;
			}

			convexPatches.uploadIndexes( p_context, surface );
			circlePatches.uploadIndexes( p_context, surface );
			segmentPatches.uploadIndexes( p_context, surface );
			concavePatches.uploadIndexes( p_context, surface );
		}
	}

	bool SES::built( const Desc::Handle p_handle ) const
	{
		const auto surfaceIt = _surfaces.bySystem.find( p_handle );
		if ( surfaceIt == _surfaces.bySystem.end() )
		{
			return false;
		}

		return std::ranges::any_of(
			surfaceIt->second, [ this ]( const SurfaceID p_surface ) { return _constructions.contains( p_surface ); }
		);
	}

	float SES::probeRadius( const Desc::Handle p_handle ) const
	{
		const auto surfaceIt = _surfaces.bySystem.find( p_handle );
		assert( surfaceIt != _surfaces.bySystem.end() );
		assert( not surfaceIt->second.empty() );

		for ( const SurfaceID surface : surfaceIt->second )
		{
			const auto constructionIt = _constructions.find( surface );
			if ( constructionIt != _constructions.end() )
			{
				return constructionIt->second->probeRadius;
			}
		}

		return SES_PROBE_RADIUS_DEFAULT;
	}

	E_SES_COMPUTE_MODE SES::computeMode( const Desc::Handle p_handle ) const
	{
		const auto surfaceIt = _surfaces.bySystem.find( p_handle );
		if ( surfaceIt == _surfaces.bySystem.end() || surfaceIt->second.empty() )
		{
			return SES_COMPUTE_MODE_DEFAULT;
		}

		for ( const SurfaceID surface : surfaceIt->second )
		{
			const auto constructionIt = _constructions.find( surface );
			if ( constructionIt != _constructions.end() )
			{
				return constructionIt->second->computeMode;
			}
		}

		return SES_COMPUTE_MODE_DEFAULT;
	}

	void SES::setVisibility( const Desc::Handle p_handle, const bool p_visible )
	{
		const auto it = _surfaces.bySystem.find( p_handle );
		if ( it == _surfaces.bySystem.end() )
		{
			return;
		}

		for ( const SurfaceID surface : it->second )
		{
			if ( not _hasPatches( surface ) )
			{
				continue;
			}

			convexPatches.setVisibility( surface, p_visible );
			circlePatches.setVisibility( surface, p_visible );
			segmentPatches.setVisibility( surface, p_visible );
			concavePatches.setVisibility( surface, p_visible );
		}
	}

	void SES::setVisibility( const Desc::Handle p_handle, const Util::Math::BitSet & p_visibility )
	{
		const auto it = _surfaces.bySystem.find( p_handle );
		if ( it == _surfaces.bySystem.end() )
		{
			return;
		}

		for ( const SurfaceID surface : it->second )
		{
			if ( not _hasPatches( surface ) )
			{
				continue;
			}

			const auto constructionIt = _constructions.find( surface );
			if ( constructionIt == _constructions.end() )
			{
				continue;
			}

			const SurfaceConstruction & construction = *constructionIt->second;
			if ( p_visibility.none() )
			{
				convexPatches.setVisibility( surface, false );
				circlePatches.setVisibility( surface, false );
				segmentPatches.setVisibility( surface, false );
				concavePatches.setVisibility( surface, false );
				continue;
			}

			if ( construction.visibility.atomIds.size() >= construction.convexPatchNb )
			{
				convexPatches.setIndices(
					surface,
					_filterPatchIndices(
						construction.convexPatchNb,
						[ & ]( const uint32_t p_patch )
						{ return _isSortedAtomVisible( construction, p_patch, p_visibility ); }
					)
				);
			}
			else
			{
				convexPatches.setVisibility( surface, true );
			}

			if ( construction.visibility.circleAtoms.size() == construction.circlePatchNb )
			{
				circlePatches.setIndices(
					surface,
					_filterPatchIndices(
						construction.circlePatchNb,
						[ & ]( const uint32_t p_patch )
						{
							const auto & atoms = construction.visibility.circleAtoms[ p_patch ];
							return _isSortedAtomVisible( construction, atoms[ 0 ], p_visibility )
								   && _isSortedAtomVisible( construction, atoms[ 1 ], p_visibility );
						}
					)
				);
			}
			else
			{
				circlePatches.setVisibility( surface, true );
			}

			if ( construction.visibility.segmentAtoms.size() == construction.segmentPatchNb )
			{
				segmentPatches.setIndices(
					surface,
					_filterPatchIndices(
						construction.segmentPatchNb,
						[ & ]( const uint32_t p_patch )
						{
							const auto & atoms = construction.visibility.segmentAtoms[ p_patch ];
							return _isSortedAtomVisible( construction, atoms[ 0 ], p_visibility )
								   && _isSortedAtomVisible( construction, atoms[ 1 ], p_visibility );
						}
					)
				);
			}
			else
			{
				segmentPatches.setVisibility( surface, true );
			}

			if ( construction.visibility.concaveAtoms.size() == construction.concavePatchNb )
			{
				concavePatches.setIndices(
					surface,
					_filterPatchIndices(
						construction.concavePatchNb,
						[ & ]( const uint32_t p_patch )
						{
							const auto & atoms = construction.visibility.concaveAtoms[ p_patch ];
							return atoms[ 0 ] >= 0 && atoms[ 1 ] >= 0 && atoms[ 2 ] >= 0
								   && _isSortedAtomVisible(
									   construction, static_cast<uint32_t>( atoms[ 0 ] ), p_visibility
								   )
								   && _isSortedAtomVisible(
									   construction, static_cast<uint32_t>( atoms[ 1 ] ), p_visibility
								   )
								   && _isSortedAtomVisible(
									   construction, static_cast<uint32_t>( atoms[ 2 ] ), p_visibility
								   );
						}
					)
				);
			}
			else
			{
				concavePatches.setVisibility( surface, true );
			}
		}
	}

	void SES::setRepresentation(
		const Desc::Handle		  p_handle,
		const RepresentationIndex p_representation,
		const RepresentationIndex p_opacityRepresentation
	)
	{
		const auto it = _surfaces.bySystem.find( p_handle );
		if ( it == _surfaces.bySystem.end() )
		{
			return;
		}

		for ( const SurfaceID surface : it->second )
		{
			if ( not _hasPatches( surface ) )
			{
				continue;
			}

			convexPatches.setRepresentation( surface, p_representation, p_opacityRepresentation );
			circlePatches.setRepresentation( surface, p_representation, p_opacityRepresentation );
			segmentPatches.setRepresentation( surface, p_representation, p_opacityRepresentation );
			concavePatches.setRepresentation( surface, p_representation, p_opacityRepresentation );
		}
	}

	SES::Surface SES::_createSurface( const SurfaceKey & p_key )
	{
		[[maybe_unused]] const auto existing = _surfaces.ids.find( p_key );
		assert( existing == _surfaces.ids.end() );

		Surface surface;
		surface.id	   = _surfaces.nextID++;
		surface.system = p_key.system;
		surface.scope  = p_key.scope;
		surface.index  = p_key.index;

		_surfaces.ids.emplace( p_key, surface.id );
		_surfaces.bySystem[ p_key.system ].emplace_back( surface.id );
		return surface;
	}

	SES::Surface SES::_getOrCreateSurface( const SurfaceKey & p_key )
	{
		const auto it = _surfaces.ids.find( p_key );
		if ( it == _surfaces.ids.end() )
		{
			return _createSurface( p_key );
		}

		return Surface { it->second, p_key.system, p_key.scope, p_key.index };
	}

	bool SES::_unregisterCudaInputSourceBuffers( Context::ContextWrapper & p_context )
	{
#ifdef VTX_CUDA_ENABLED
		const auto buffers = std::to_array<Desc::Key>( {
			Desc::Key { Layout::Atoms::ATOMS_POSITIONS },
			Desc::Key { Layout::Atoms::ATOMS_SYMBOLS },
		} );
		return _unregisterCudaBuffers( p_context, buffers );
#else
		return true;
#endif
	}

	bool SES::_unregisterCudaSurfaceBuffers( Context::ContextWrapper & p_context )
	{
#ifdef VTX_CUDA_ENABLED
		return _unregisterCudaBuffers( p_context, _surfaceBufferKeys() );
#else
		return true;
#endif
	}

	bool SES::_hasPatches( const SurfaceID p_surface ) const
	{
		return convexPatches.contains( p_surface ) && circlePatches.contains( p_surface )
			   && segmentPatches.contains( p_surface ) && concavePatches.contains( p_surface );
	}

	void SES::_constructEmptyRanges( const Surface & p_surface )
	{
		convexPatches.construct( p_surface.id, p_surface.system, 0, 0 );
		circlePatches.construct( p_surface.id, p_surface.system, 0, 0 );
		segmentPatches.construct( p_surface.id, p_surface.system, 0, 0 );
		concavePatches.construct( p_surface.id, p_surface.system, 0, 0 );
	}

} // namespace VTX::Renderer::Geometry
