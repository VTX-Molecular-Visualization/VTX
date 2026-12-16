#pragma once

#include "renderer/builder/render_graph_build.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/render_graph.hpp"
#include "renderer/renderer.hpp"
#include "renderer/resource_handler.hpp"
#include <optional>
#include <type_traits>
#include <vector>

namespace VTX::Renderer
{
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
		Cache::GraphicsConfig				   graphicsConfig;
		Cache::ColorLayout					   colorLayout;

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
		 * @brief Dirty entries.
		 */
		template<typename T>
			requires std::is_enum_v<T>
		struct DirtyEntry
		{
			Desc::Handle handle;
			T			 flags;
		};

		using DirtySystem		  = DirtyEntry<Cache::E_SYSTEM_DIRTY>;
		using DirtyRepresentation = DirtyEntry<Cache::E_REPRESENTATION_DIRTY>;

		/**
		 * @brief Pending renderer refreshes flushed at frame start.
		 */
		Cache::E_RENDERER_DIRTY			 dirtyRenderer = Cache::E_RENDERER_DIRTY::NONE;
		std::vector<DirtySystem>		 dirtySystems;
		std::vector<DirtyRepresentation> dirtyRepresentations;
		bool							 flushRetried = false;

		/**
		 * @brief Renderer infos.
		 */
		StructInfos infos;

		/**
		 * @brief Cached data to update.
		 */
		Cache::Camera						camera;
		Cache::Voxels						voxels;
		ResourcePool<Cache::System>			systems;
		ResourcePool<Cache::Mesh>			meshes;
		ResourcePool<Cache::Representation> representations;

		/**
		 * @brief Pending callback.
		 */
		Util::AtomicCallback onPending;
	};
} // namespace VTX::Renderer
