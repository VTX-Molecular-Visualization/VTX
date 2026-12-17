#pragma once

#include "renderer/descriptors.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include <core/struct/topology.hpp>

namespace VTX::Renderer::Builder::System
{
	struct Registry
	{
		static void clearSystemRanges( Layouts & p_layouts, Geometries & p_geometries );

		static void removeSystemConstruction( Geometries & p_geometries, const Desc::Handle p_handle );

		static void registerSystem(
			Geometries &				   p_geometries,
			Layouts &					   p_layouts,
			const Desc::Handle			   p_handle,
			const Core::Struct::Topology & p_topology
		);
	};
} // namespace VTX::Renderer::Builder::System
