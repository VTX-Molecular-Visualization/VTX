#include "renderer/builder/system/registry.hpp"

namespace VTX::Renderer::Builder::System
{
	void Registry::clearSystemRanges(
		Layouts &						   p_layouts,
		Geometries &					   p_geometries,
		std::unordered_set<Desc::Handle> & p_geometryRefreshSystems
	)
	{
		p_layouts.clearSystems();
		p_geometries.clearSystemRanges();
		p_geometryRefreshSystems.clear();
	}

	void Registry::removeSystemConstruction(
		Context::ContextWrapper & p_context,
		Geometries &			  p_geometries,
		const Desc::Handle		  p_handle
	)
	{
		p_geometries.removeSystemConstruction( p_context, p_handle );
	}

	void Registry::registerSystem(
		const ResourcePool<Cache::System> & p_systems,
		Geometries &						p_geometries,
		Layouts &							p_layouts,
		const Desc::Handle					p_handle
	)
	{
		const Cache::System & system = p_systems.get( p_handle );

		p_geometries.registerSystem( p_handle, system );
		p_layouts.atoms.add( p_handle, p_geometries.spheres.size( p_handle ) );
	}
} // namespace VTX::Renderer::Builder::System
