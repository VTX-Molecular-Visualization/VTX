#pragma once

#include "renderer/cache/representation.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/representation.hpp"
#include "renderer/resource_handler.hpp"
#include "renderer/source/system.hpp"

namespace VTX::Renderer::Builder::System
{
	struct Visibility
	{
		using Representations = ResourceHandler<Cache::Representation, Source::Key>;

		static void refreshGeometryVisibility(
			Context::ContextWrapper & p_context,
			const Source::System &	  p_source,
			const Source::Key		  p_system,
			const Desc::Handle		  p_handle,
			const Representations &	  p_representations,
			Layouts &				  p_layouts,
			Geometries &			  p_geometries
		);

	  private:
		static void _constructRibbon(
			const Core::Struct::Topology & p_topology,
			Layouts &					   p_layouts,
			Geometries &				   p_geometries,
			const Desc::Handle			   p_handle
		);

		static void _constructSES(
			Context::ContextWrapper & p_context,
			const Source::System &	  p_source,
			const Source::Key		  p_system,
			Layouts &				  p_layouts,
			Geometries &			  p_geometries,
			const Desc::Handle		  p_handle,
			const float				  p_probeRadius,
			const E_SES_COMPUTE_MODE  p_computeMode,
			const RepresentationIndex p_representation
		);
	};
} // namespace VTX::Renderer::Builder::System
