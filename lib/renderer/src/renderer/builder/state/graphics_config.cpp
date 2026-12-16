#include "renderer/builder/state/graphics_config.hpp"
#include "renderer/builder/post_process/blur.hpp"
#include "renderer/builder/post_process/chromatic_aberration.hpp"
#include "renderer/builder/post_process/crt.hpp"
#include "renderer/builder/post_process/outline.hpp"
#include "renderer/builder/post_process/pixelize.hpp"
#include "renderer/builder/post_process/selection.hpp"
#include "renderer/builder/post_process/shading.hpp"
#include "renderer/builder/post_process/ssao.hpp"
#include "renderer/builder/post_process/tone_mapping.hpp"

namespace VTX::Renderer::Builder::State
{
	void GraphicsConfig::upload( Context::ContextWrapper & p_context, const VTX::Renderer::GraphicsConfig & p_config )
	{
		PostProcess::Shading::upload( p_context, p_config.shading, p_config.fog, p_config.ssao );
		if ( p_config.shading.mode == Config::E_SHADING::PBR )
		{
			PostProcess::ToneMapping::upload( p_context, p_config.toneMapping );
		}

		if ( p_config.ssao )
		{
			PostProcess::SSAO::upload( p_context, *p_config.ssao );
			PostProcess::BlurX::upload( p_context, *p_config.ssao );
			PostProcess::BlurY::upload( p_context, *p_config.ssao );
		}
		if ( p_config.outline )
		{
			PostProcess::Outline::upload( p_context, *p_config.outline );
		}
		if ( p_config.chromaticAberration )
		{
			PostProcess::ChromaticAberration::upload( p_context, *p_config.chromaticAberration );
		}
		if ( p_config.pixelize )
		{
			PostProcess::Pixelize::upload( p_context, *p_config.pixelize );
		}
		if ( p_config.crt )
		{
			PostProcess::CRT::upload( p_context, *p_config.crt );
		}
		if ( p_config.selection )
		{
			PostProcess::Selection::upload( p_context, *p_config.selection );
		}
	}
} // namespace VTX::Renderer::Builder::State
