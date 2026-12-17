#pragma once

#include "renderer/builder/render_graph_build.hpp"
#include "renderer/cache/camera.hpp"
#include "renderer/cache/mesh.hpp"
#include "renderer/cache/model.hpp"
#include "renderer/cache/palette.hpp"
#include "renderer/cache/representation.hpp"
#include "renderer/cache/system.hpp"
#include "renderer/cache/voxel.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/render_graph.hpp"
#include "renderer/renderer.hpp"
#include "renderer/resource_handler.hpp"
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <util/enum.hpp>
#include <vector>

namespace VTX::Renderer
{
	/**
	 * @brief Renderer dirty states.
	 */
	enum struct E_RENDERER_DIRTY : uint16_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		NONE			  = 0,
		DRAW_RANGES		  = 1 << 0,
		COMMAND_BUFFER	  = 1 << 1,
		NEED_UPDATE		  = 1 << 2,
		GRAPH			  = 1 << 3,
		REPRESENTATIONS	  = 1 << 4,
		CAMERA			  = 1 << 5,
		MODELS			  = 1 << 6,
		PALETTE			  = 1 << 7,
		GRAPHICS_CONFIG	  = 1 << 8,
		VOXELS			  = 1 << 9,
		ENVIRONMENT		  = 1 << 10,
		MATERIAL_TEXTURES = 1 << 11,
		ALL = DRAW_RANGES | COMMAND_BUFFER | NEED_UPDATE | GRAPH | REPRESENTATIONS | CAMERA | MODELS | PALETTE
			| GRAPHICS_CONFIG | VOXELS | ENVIRONMENT | MATERIAL_TEXTURES
	};

	struct Renderer::Impl
	{
		/**
		 * @brief Render graph to handle the rendering pipeline.
		 */
		RenderGraph graph;

		/**
		 * @brief Current pipeline configuration.
		 */
		std::optional<Builder::PipelineConfig> config;
		GraphicsConfig						   graphicsConfig;
		Cache::Palette						   palette;

		/**
		 * @brief Render queue built from the graph.
		 */
		Desc::RenderQueue queue;

		/**
		 * @brief Vertex layouts.
		 */
		Layouts layouts;

		/**
		 * @brief Geometries.
		 */
		Geometries geometries;

		/**
		 * @brief Wrapper to handle the graphic APIs.
		 */
		Context::ContextWrapper context;

		/**
		 * @brief Size.
		 */
		size_t width  = 0;
		size_t height = 0;

		/**
		 * @brief Force update each frame.
		 */
		bool forceUpdate = false;

		/**
		 * @brief Pending renderer refreshes flushed at frame start.
		 */
		E_RENDERER_DIRTY										dirtyRenderer = E_RENDERER_DIRTY::NONE;
		std::unordered_map<Source::Key, Source::E_SYSTEM_DIRTY> dirtySystems;
		std::vector<Desc::Handle>								removedSystems;
		bool													flushRetried = false;

		/**
		 * @brief Renderer infos.
		 */
		StructInfos infos;

		/**
		 * @brief Cached data to update.
		 */
		Cache::Camera										camera;
		Cache::Voxel										voxels;
		ResourceHandler<Cache::Model, Source::Key>			models;
		std::unordered_map<Source::Key, Cache::System>		systems;
		std::unordered_map<Source::Key, Cache::Mesh>		meshes;
		ResourceHandler<Cache::Representation, Source::Key> representations;

		/**
		 * @brief Data providers.
		 */
		const Source::System * systemSource = nullptr;
		const Source::Mesh *   meshSource	= nullptr;

		/**
		 * @brief Pending callback.
		 */
		Util::AtomicCallback onPending;
	};
} // namespace VTX::Renderer
