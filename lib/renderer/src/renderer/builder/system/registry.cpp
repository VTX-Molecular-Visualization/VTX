#include "renderer/builder/system/registry.hpp"

namespace VTX::Renderer::Builder::System
{
	void Registry::clearSystemRanges( Layouts & p_layouts, Geometries & p_geometries )
	{
		p_layouts.clearSystems();
		p_geometries.clearSystemRanges();
	}

	void Registry::removeSystemConstruction( Geometries & p_geometries, const Desc::Handle p_handle )
	{ p_geometries.removeSystemConstruction( p_handle ); }

	void Registry::registerSystem(
		Geometries &				   p_geometries,
		Layouts &					   p_layouts,
		const Desc::Handle			   p_handle,
		const Core::Struct::Topology & p_topology
	)
	{
		p_geometries.registerSystem( p_handle, p_topology );
		p_layouts.atoms.add( p_handle, p_geometries.spheres.size( p_handle ) );
	}
} // namespace VTX::Renderer::Builder::System
