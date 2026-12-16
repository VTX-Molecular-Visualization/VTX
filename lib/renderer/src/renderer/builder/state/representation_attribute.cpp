#include "renderer/builder/state/representation_attribute.hpp"
#include <util/math.hpp>

namespace VTX::Renderer::Builder::State
{
	namespace
	{
		RepresentationAttribute::Data _build( const VTX::Renderer::Representation & p_representation )
		{
			bool		isSphereRadiusFixed = p_representation.isRadiusSphereFixed;
			const float cylinderRadius		= p_representation.radiusCylinder;
			float		sphereRadiusFixed	= p_representation.radiusSphereFixed;

			if ( p_representation.hasSphere && p_representation.hasCylinder )
			{
				if ( isSphereRadiusFixed && sphereRadiusFixed < cylinderRadius )
				{
					sphereRadiusFixed = cylinderRadius;
				}
			}
			else if ( not p_representation.hasSphere && p_representation.hasCylinder )
			{
				isSphereRadiusFixed = true;
				sphereRadiusFixed	= cylinderRadius;
			}

			return RepresentationAttribute::Data {
				sphereRadiusFixed,
				p_representation.radiusSphereAdd,
				isSphereRadiusFixed,
				p_representation.radiusCylinder,
				p_representation.cylinderColorBlending,
				p_representation.ribbonColorBlending,
				p_representation.sesProbeRadius,
			};
		}
	} // namespace

	Cache::Representation RepresentationAttribute::buildCache( const VTX::Renderer::Representation & p_representation )
	{
		bool	   showSphere	= p_representation.hasSphere;
		bool	   showCylinder = p_representation.hasCylinder;
		bool	   showRibbon	= p_representation.hasRibbon;
		const bool showSes		= p_representation.hasSes;

		const bool isSphereRadiusFixed = p_representation.isRadiusSphereFixed;

		if ( showSes )
		{
			showSphere	 = false;
			showCylinder = false;
			showRibbon	 = false;
		}
		else if ( showSphere && not isSphereRadiusFixed )
		{
			showCylinder = false;
			showRibbon	 = false;
		}
		else if ( not showSphere && showCylinder )
		{
			showSphere = true;
		}

		return Cache::Representation {
			Cache::Representation::Data { &p_representation }, showSphere, showCylinder, showRibbon, showSes
		};
	}

	void RepresentationAttribute::refreshCache( Cache::Representation & p_cache )
	{
		const Cache::Representation refreshed = buildCache( *p_cache.data.rep );

		p_cache.showSphere	 = refreshed.showSphere;
		p_cache.showCylinder = refreshed.showCylinder;
		p_cache.showRibbon	 = refreshed.showRibbon;
		p_cache.showSes		 = refreshed.showSes;
	}

	std::vector<RepresentationAttribute::Data> RepresentationAttribute::build(
		const ResourcePool<Cache::Representation> & p_representations
	)
	{
		std::vector<Data> data;

		if ( p_representations.empty() )
		{
			data.emplace_back( _build( VTX::Renderer::Representation {} ) );
			return data;
		}

		Desc::Handle lastHandle = 0;
		for ( const auto entry : p_representations.entries() )
		{
			lastHandle = Util::Math::max( lastHandle, entry.handle );
		}

		const VTX::Renderer::Representation fallback {};
		for ( Desc::Handle handle = 0; handle <= lastHandle; ++handle )
		{
			const VTX::Renderer::Representation & representation
				= p_representations.contains( handle ) ? *p_representations.get( handle ).data.rep : fallback;
			data.emplace_back( _build( representation ) );
		}

		return data;
	}
} // namespace VTX::Renderer::Builder::State
