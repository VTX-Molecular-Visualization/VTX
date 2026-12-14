#include "renderer/builder/system/visibility.hpp"
#include "renderer/builder/system/atom_attribute.hpp"
#include <cassert>
#include <util/constants.hpp>
#include <util/logger.hpp>
#include <util/math.hpp>

namespace VTX::Renderer::Builder::System
{
	void Visibility::refreshGeometryVisibility(
		Context::ContextWrapper &					p_context,
		const ResourcePool<Cache::System> &			p_systems,
		const ResourcePool<Cache::Representation> & p_representations,
		Layouts &									p_layouts,
		Geometries &								p_geometries,
		const Desc::Handle							p_handle
	)
	{
		const Cache::System & systemCache = p_systems.get( p_handle );

		auto				visibleSpheres	  = *systemCache.data.visibility;
		auto				visibleCylinders  = *systemCache.data.visibility;
		auto				visibleRibbons	  = *systemCache.data.visibility;
		auto				visibleSesAtoms	  = *systemCache.data.visibility;
		bool				requestedRibbon	  = false;
		bool				requestedSes	  = false;
		bool				hasSesProbeRadius = false;
		bool				hasSesComputeMode = false;
		float				sesProbeRadius	  = SES_PROBE_RADIUS_DEFAULT;
		E_SES_COMPUTE_MODE	sesComputeMode	  = SES_COMPUTE_MODE_DEFAULT;
		RepresentationIndex sesRepresentation = 0;

		for ( const auto & [ preset, ranges ] : *systemCache.data.presetAtoms )
		{
			const RepresentationIndex representationIndex = AtomAttribute::representationIndex( systemCache, preset );
			assert( p_representations.contains( representationIndex ) );

			const auto & representation = p_representations.get( representationIndex );
			if ( not representation.showSphere )
			{
				visibleSpheres.subtractInPlace( ranges );
			}
			if ( not representation.showCylinder )
			{
				visibleCylinders.subtractInPlace( ranges );
			}
			if ( not representation.showRibbon )
			{
				visibleRibbons.subtractInPlace( ranges );
			}
			else if ( systemCache.data.visibility->any( ranges ) )
			{
				requestedRibbon = true;
			}
			const E_SES_COMPUTE_MODE representationComputeMode = representation.data.rep->sesComputeMode;
			const E_SES_COMPUTE_MODE representationCategories
				= representationComputeMode & ~E_SES_COMPUTE_MODE::MIXED;
			if ( representation.showSes && representationCategories != E_SES_COMPUTE_MODE::NONE )
			{
				requestedSes = true;

				const float representationProbeRadius = representation.data.rep->sesProbeRadius;
				if ( not hasSesProbeRadius )
				{
					sesProbeRadius	  = representationProbeRadius;
					sesRepresentation = representationIndex;
					hasSesProbeRadius = true;
				}
				else if ( Util::Math::abs( sesProbeRadius - representationProbeRadius ) > EPSILON )
				{
					VTX_WARNING(
						"Multiple visible SES probe radii on the same system. Using {} and ignoring {}.",
						sesProbeRadius,
						representationProbeRadius
					);
				}
				if ( not hasSesComputeMode )
				{
					sesComputeMode	  = representationComputeMode;
					hasSesComputeMode = true;
				}
				else if ( sesComputeMode != representationComputeMode )
				{
					VTX_WARNING( "Multiple visible SES modes on the same system. Using first one." );
				}
			}
			else
			{
				visibleSesAtoms.subtractInPlace( ranges );
			}
		}

		if ( requestedRibbon && not p_geometries.ribbons.built( p_handle ) )
		{
			_constructRibbon( p_systems, p_layouts, p_geometries, p_handle );
		}
		if ( not requestedSes )
		{
			p_geometries.ses.remove( p_context, p_handle );
		}
		else if (
			p_geometries.ses.built( p_handle )
			&& ( Util::Math::abs( p_geometries.ses.probeRadius( p_handle ) - sesProbeRadius ) > EPSILON
				 || p_geometries.ses.computeMode( p_handle ) != sesComputeMode )
		)
		{
			p_geometries.ses.invalidateForRecompute( p_context, p_handle );
			_constructSES(
				p_context,
				p_systems,
				p_layouts,
				p_geometries,
				p_handle,
				sesProbeRadius,
				sesComputeMode,
				sesRepresentation
			);
		}
		else if ( not p_geometries.ses.built( p_handle ) )
		{
			_constructSES(
				p_context,
				p_systems,
				p_layouts,
				p_geometries,
				p_handle,
				sesProbeRadius,
				sesComputeMode,
				sesRepresentation
			);
		}

		p_geometries.spheres.setVisibility( p_handle, visibleSpheres );
		p_geometries.cylinders.setVisibility( p_handle, visibleCylinders );
		p_geometries.ribbons.setVisibility( p_handle, visibleRibbons );
		p_geometries.ses.setVisibility( p_handle, visibleSesAtoms );
	}

	void Visibility::_constructRibbon(
		const ResourcePool<Cache::System> & p_systems,
		Layouts &							p_layouts,
		Geometries &						p_geometries,
		const Desc::Handle					p_handle
	)
	{
		const Cache::System & system = p_systems.get( p_handle );

		p_geometries.ribbons.registerSystem( p_handle, system );

		const auto & construction = p_geometries.ribbons.construction( p_handle );
		if ( not construction.isEmpty )
		{
			p_layouts.residues.add( p_handle, static_cast<uint32_t>( construction.residues.size() ) );
		}
	}

	void Visibility::_constructSES(
		Context::ContextWrapper &			p_context,
		const ResourcePool<Cache::System> & p_systems,
		Layouts &							p_layouts,
		Geometries &						p_geometries,
		const Desc::Handle					p_handle,
		const float							p_probeRadius,
		const E_SES_COMPUTE_MODE			p_computeMode,
		const RepresentationIndex			p_representation
	)
	{
		const Cache::System & system = p_systems.get( p_handle );
		p_geometries.constructSES(
			p_context,
			p_handle,
			system,
			p_layouts.atoms.offset( p_handle ),
			p_probeRadius,
			p_computeMode,
			p_representation
		);
	}
} // namespace VTX::Renderer::Builder::System
