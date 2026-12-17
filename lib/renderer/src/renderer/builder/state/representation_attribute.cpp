#include "renderer/builder/state/representation_attribute.hpp"

namespace VTX::Renderer::Builder::State
{
	namespace
	{
		RepresentationAttribute::Data _build( const VTX::Renderer::Representation & p_representation )
		{
			bool		isSphereRadiusFixed = p_representation.isRadiusSphereFixed;
			const float cylinderRadius		= p_representation.radiusCylinder;
			float		sphereRadiusFixed	= p_representation.radiusSphereFixed;
			float		sphereOpacity		= p_representation.sphereOpacity;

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
				sphereOpacity		= p_representation.cylinderOpacity;
			}

			return RepresentationAttribute::Data {
				sphereRadiusFixed,
				p_representation.radiusSphereAdd,
				isSphereRadiusFixed,
				p_representation.radiusCylinder,
				p_representation.cylinderColorBlending,
				p_representation.ribbonColorBlending,
				p_representation.sesProbeRadius,
				sphereOpacity,
				p_representation.cylinderOpacity,
				p_representation.ribbonOpacity,
				p_representation.sesOpacity,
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
		const bool isSesOpaque		   = p_representation.sesOpacity >= OPACITY_MAX;

		if ( showSes && isSesOpaque )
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

		return Cache::Representation { p_representation, showSphere, showCylinder, showRibbon, showSes };
	}

	std::vector<RepresentationAttribute::Data> RepresentationAttribute::build(
		const ResourceHandler<Cache::Representation, Source::Key> & p_representations
	)
	{
		const Data fallback = _build( VTX::Renderer::Representation {} );

		std::vector<Data> data = p_representations.toHandleArray(
			fallback, []( const Cache::Representation & p_representation ) { return _build( p_representation.data ); }
		);
		if ( data.empty() )
		{
			data.emplace_back( fallback );
		}

		return data;
	}
} // namespace VTX::Renderer::Builder::State
