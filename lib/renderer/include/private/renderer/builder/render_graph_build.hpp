#pragma once

#include "renderer/cache/transparency.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/graph_builder.hpp"
#include "renderer/graphics_config.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/render_graph.hpp"
#include <optional>
#include <util/types.hpp>

namespace VTX::Renderer::Builder
{
	/**
	 * @brief Default pipeline configuration.
	 */
	struct PipelineConfig
	{
		bool				  enableSSAO				= false;
		Config::E_SSAO_METHOD ssaoMethod				= Config::SSAO_METHOD_DEFAULT;
		float				  ssaoScale					= Config::SSAO_SCALE_DEFAULT;
		Config::E_SHADING	  shadingMode				= Config::SHADING_MODE_DEFAULT;
		bool				  enableOutline				= false;
		bool				  enableSelection			= false;
		bool				  enableChromaticAberration = false;
		bool				  enablePixelize			= false;
		bool				  enableCRT					= false;
		bool				  enableEnvironment			= false;
		uint32_t			  environmentFaceSize		= 1;
		Cache::Transparency	  transparency;

		bool operator==( const PipelineConfig & ) const = default;
	};

	struct DefaultRenderGraph
	{
		static GraphBuilder build( const PipelineConfig &, const Layouts &, const Geometries & );
	};

	struct RenderGraphRuntime
	{
		static PipelineConfig pipelineConfig( const GraphicsConfig &, const Cache::Transparency & );

		static bool refreshGraph(
			const GraphicsConfig &,
			const Cache::Transparency &,
			std::optional<PipelineConfig> &,
			RenderGraph &,
			Desc::RenderQueue &,
			const Layouts &,
			const Geometries &
		);

		static void compileTransparency( Context::ContextWrapper & );

		static void rebuildCommandBuffer(
			Context::ContextWrapper &,
			const Desc::RenderQueue &,
			const Desc::Resources &
		);
	};
} // namespace VTX::Renderer::Builder
