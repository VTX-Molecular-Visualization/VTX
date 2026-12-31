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

		bool _isTransparent( const float p_opacity ) { return p_opacity < OPACITY_MAX; }
	} // namespace

	Cache::Representation RepresentationAttribute::buildCache( const VTX::Renderer::Representation & p_representation )
	{
		const Data data		  = _build( p_representation );
		const bool showSphere = p_representation.hasSphere || p_representation.hasCylinder;

		return Cache::Representation {
			.data		  = p_representation,
			.showSphere	  = showSphere,
			.showCylinder = p_representation.hasCylinder,
			.showRibbon	  = p_representation.hasRibbon,
			.showSes	  = p_representation.hasSes,
			.transparency = { .sphere	= showSphere && _isTransparent( data.sphereOpacity ),
							  .cylinder = p_representation.hasCylinder && _isTransparent( data.cylinderOpacity ),
							  .ribbon	= p_representation.hasRibbon && _isTransparent( data.ribbonOpacity ),
							  .ses		= p_representation.hasSes && _isTransparent( data.sesOpacity ) },
		};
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
