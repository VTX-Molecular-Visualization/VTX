#include "app/pass/mesh_updater.hpp"
#include "app/helper/source.hpp"
#include "app/services.hpp"
#include <core/struct/mesh.hpp>
#include <renderer/renderer.hpp>
#include <util/math/transform.hpp>

namespace VTX::App::Pass
{
	MeshUpdater::MeshUpdater()
	{
		auto & reg = REG();

		_meshLoadConnection = HUB().connect<Events::MeshLoad, &MeshUpdater::_onMeshLoad>( this );
		_transformUpdatedConnection
			= reg.on_update<Util::Math::Transform>().connect<&MeshUpdater::_onUpdateTransform>( this );
		_meshDestroyedConnection = reg.on_destroy<Core::Struct::Mesh>().connect<&MeshUpdater::_onDestroyMesh>( this );

		RENDERER().setMeshSource( *this );
	}

	MeshUpdater::~MeshUpdater()
	{
		if ( ECS::hasCtx<Renderer::Renderer>() )
		{
			RENDERER().unsetMeshSource();
		}
	}

	const Core::Struct::Mesh & MeshUpdater::mesh( const Renderer::Source::Key p_mesh ) const
	{ return REG().get<Core::Struct::Mesh>( Helper::Source::toEntity( p_mesh ) ); }

	void MeshUpdater::_onMeshLoad( const Events::MeshLoad & p_event )
	{
		const auto & transform = REG().get<Util::Math::Transform>( p_event.mesh );
		RENDERER().addMesh( Helper::Source::toKey( p_event.mesh ), transform.computeMatrix() );
	}

	void MeshUpdater::_onUpdateTransform( Registry & p_registry, const Entity p_entity )
	{
		if ( not p_registry.all_of<Core::Struct::Mesh>( p_entity ) )
		{
			return;
		}

		const auto & transform = p_registry.get<Util::Math::Transform>( p_entity );
		RENDERER().setMeshTransform( Helper::Source::toKey( p_entity ), transform.computeMatrix() );
	}

	void MeshUpdater::_onDestroyMesh( Registry &, const Entity p_entity )
	{ RENDERER().removeMesh( Helper::Source::toKey( p_entity ) ); }
} // namespace VTX::App::Pass
