#pragma once

#include "renderer/descriptors.hpp"
#include "renderer/graph_builder.hpp"

namespace VTX::Renderer
{

	/**
	 * @brief A graph with nodes (passes) and links.
	 */
	class RenderGraph
	{
	  public:
		/**
		 * @brief Accessors.
		 */
		const Desc::Resources & getResources() const noexcept { return _resources; }

		const Desc::PassList & getPasses() const noexcept { return _passes; }

		/**
		 * @brief Validate graph and build render queue.
		 * @return
		 */
		Desc::RenderQueue build();

		/**
		 * @brief Add data from builder.
		 */
		void add( const GraphBuilder & );

		/**
		 * @brief Set data from builder.
		 */
		void set( GraphBuilder && );

		/**
		 * @brief Clear graph.
		 */
		void clear();

	  private:
		Desc::Resources _resources;
		Desc::PassList	_passes;
	};

} // namespace VTX::Renderer
