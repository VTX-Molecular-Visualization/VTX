#pragma once

#include "renderer/context/context_wrapper.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/geometry/base_geometry.hpp"
#include "renderer/representation.hpp"
#include "util/math/bitset.hpp"
#include "util/types.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace VTX::Renderer::Geometry
{
	class SES
	{
	  public:
		using SurfaceID = uint32_t;

		struct Surface
		{
			SurfaceID		   id	  = 0;
			Desc::Handle	   system = Desc::NO_HANDLE;
			E_SES_COMPUTE_MODE scope  = E_SES_COMPUTE_MODE::NONE;
			uint32_t		   index  = 0;
		};

		struct SurfaceKey
		{
			Desc::Handle	   system = Desc::NO_HANDLE;
			E_SES_COMPUTE_MODE scope  = E_SES_COMPUTE_MODE::NONE;
			uint32_t		   index  = 0;

			[[nodiscard]] bool operator<( const SurfaceKey & p_other ) const
			{
				if ( system != p_other.system )
				{
					return system < p_other.system;
				}

				if ( scope != p_other.scope )
				{
					return scope < p_other.scope;
				}

				return index < p_other.index;
			}
		};

		struct SurfaceRegistry
		{
			void clear()
			{
				nextID = 1;
				ids.clear();
				bySystem.clear();
			}

			SurfaceID									   nextID = 1;
			std::map<SurfaceKey, SurfaceID>				   ids;
			std::map<Desc::Handle, std::vector<SurfaceID>> bySystem;
		};

		class PatchGeometry : public Desc::Geometry
		{
		  public:
			void construct( SurfaceID p_surface, Desc::Handle p_system, uint32_t p_offset, uint32_t p_count );
			void remove( SurfaceID p_surface );
			void clear();

			[[nodiscard]] bool contains( SurfaceID p_surface ) const;

			void setVisibility( SurfaceID p_surface, bool p_visible );
			void setIndices( SurfaceID p_surface, std::vector<Indice> p_indices );
			void setRepresentation(
				SurfaceID			p_surface,
				RepresentationIndex p_representation,
				RepresentationIndex p_opacityRepresentation
			);

			void resize( Context::ContextWrapper & p_context, uint32_t p_capacity ) const;
			void uploadIndexes( Context::ContextWrapper & p_context, SurfaceID p_surface ) const;

			[[nodiscard]] std::vector<Desc::DrawIndirectRecord> toIndexPullingDrawIndirectCommands() const;

		  private:
			struct Data
			{
				Desc::Handle		system;
				RepresentationIndex representation;
				RepresentationIndex opacityRepresentation;
				uint32_t			offset;
				uint32_t			count;
				std::vector<Indice> indices;
			};

			std::map<SurfaceID, Data> _data;
		};

		enum class E_POOL : uint8_t
		{
			ATOM,
			CIRCLE,
			SEGMENT,
			PROBE,
			SECTOR,
			COUNT
		};

		using PoolSizes = std::array<uint32_t, toUnderlying( E_POOL::COUNT )>;

		SES();
		~SES();

		static constexpr uint32_t MAX_PROBE_NEIGHBOR_NB = 32u;
		static constexpr uint32_t VERTICES_PER_PATCH	= 6u;

		static constexpr std::string_view BUFFER_ATOMS				   = "SES.Atoms";
		static constexpr std::string_view BUFFER_ATOM_IDS			   = "SES.AtomIds";
		static constexpr std::string_view BUFFER_SECTORS			   = "SES.Sectors";
		static constexpr std::string_view BUFFER_PROBES				   = "SES.Probes";
		static constexpr std::string_view BUFFER_PROBE_ATOM_INDICES	   = "SES.ProbesAtomIndices";
		static constexpr std::string_view BUFFER_PROBE_NEIGHBORS	   = "SES.ProbeNeighbors";
		static constexpr std::string_view BUFFER_CONVEX_PATCH_ELEMENTS = "SES.ConvexPatches.Elements";
		static constexpr std::string_view BUFFER_CIRCLE_PATCH_ATOMS	   = "SES.CirclePatches.Atoms";
		static constexpr std::string_view BUFFER_SEGMENT_PATCH_IDS	   = "SES.SegmentPatches.Ids";

		static constexpr std::string_view GEOMETRY_CONVEX_PATCHES  = "SES.ConvexPatches";
		static constexpr std::string_view GEOMETRY_CIRCLE_PATCHES  = "SES.CirclePatches";
		static constexpr std::string_view GEOMETRY_SEGMENT_PATCHES = "SES.SegmentPatches";
		static constexpr std::string_view GEOMETRY_CONCAVE_PATCHES = "SES.ConcavePatches";
		static constexpr std::string_view INDIRECT_CONVEX_PATCHES  = "Indirect.SES.ConvexPatches";
		static constexpr std::string_view INDIRECT_CIRCLE_PATCHES  = "Indirect.SES.CirclePatches";
		static constexpr std::string_view INDIRECT_SEGMENT_PATCHES = "Indirect.SES.SegmentPatches";
		static constexpr std::string_view INDIRECT_CONCAVE_PATCHES = "Indirect.SES.ConcavePatches";
		static constexpr std::string_view INDEX_CONVEX_PATCHES	   = "Index.SES.ConvexPatches";
		static constexpr std::string_view INDEX_CIRCLE_PATCHES	   = "Index.SES.CirclePatches";
		static constexpr std::string_view INDEX_SEGMENT_PATCHES	   = "Index.SES.SegmentPatches";
		static constexpr std::string_view INDEX_CONCAVE_PATCHES	   = "Index.SES.ConcavePatches";

		PatchGeometry convexPatches;
		PatchGeometry circlePatches;
		PatchGeometry segmentPatches;
		PatchGeometry concavePatches;

		struct SurfaceConstruction;

		void construct(
			Context::ContextWrapper &	   p_context,
			Desc::Handle				   p_handle,
			const Core::Struct::Topology & p_topology,
			std::span<const Vec3f>		   p_positions,
			uint32_t					   p_inputAtomOffset,
			float						   p_probeRadius,
			E_SES_COMPUTE_MODE			   p_computeMode
		);

		void resize( Context::ContextWrapper & p_context );

		void clear();
		void remove( Desc::Handle p_handle );
		void invalidateForRecompute( Desc::Handle p_handle );

		[[nodiscard]] std::vector<Desc::Handle> takeLostSystems();

		void uploadIndexes( Context::ContextWrapper & p_context, Desc::Handle p_handle );

		[[nodiscard]] bool				 built( Desc::Handle p_handle ) const;
		[[nodiscard]] float				 probeRadius( Desc::Handle p_handle ) const;
		[[nodiscard]] E_SES_COMPUTE_MODE computeMode( Desc::Handle p_handle ) const;

		void setVisibility( Desc::Handle p_handle, bool p_visible );
		void setVisibility( Desc::Handle p_handle, const Util::Math::BitSet & p_visibility );
		void setRepresentation(
			Desc::Handle		p_handle,
			RepresentationIndex p_representation,
			RepresentationIndex p_opacityRepresentation
		);

	  protected:
		std::map<SurfaceID, std::unique_ptr<SurfaceConstruction>> _constructions;

	  private:
		struct Allocation
		{
			PoolSizes offsets {};
			PoolSizes capacities {};
			PoolSizes counts {};
			bool	  written = false;
		};

		Surface _createSurface( const SurfaceKey & );
		Surface _getOrCreateSurface( const SurfaceKey & );
		void	_constructSurface(
			Context::ContextWrapper &	   p_context,
			const Core::Struct::Topology & p_topology,
			std::span<const Vec3f>		   p_positions,
			uint32_t					   p_inputAtomOffset,
			float						   p_probeRadius,
			E_SES_COMPUTE_MODE			   p_computeMode,
			const Surface &				   p_surface,
			std::span<const Index>		   p_atomIndices
		);
		static bool _unregisterCudaInputSourceBuffers( Context::ContextWrapper & );
		static bool _unregisterCudaSurfaceBuffers( Context::ContextWrapper & );
		bool		_hasPatches( SurfaceID ) const;
		void		_constructEmptyRanges( const Surface & );
		void		_removeSurfaces( Desc::Handle );

		Allocation & _allocate( Context::ContextWrapper &, const SurfaceKey &, const PoolSizes & );
		void		 _reallocatePools( Context::ContextWrapper &, const SurfaceKey & );
		void		 _allocatePoolBuffers( Context::ContextWrapper & ) const;

		SurfaceRegistry					 _surfaces;
		std::map<SurfaceKey, Allocation> _allocations;
		PoolSizes						 _poolCapacities {};
		PoolSizes						 _poolEnds {};
		std::vector<Desc::Handle>		 _lostSystems;
		std::vector<Desc::Handle>		 _rejectedSystems;
	};

} // namespace VTX::Renderer::Geometry
