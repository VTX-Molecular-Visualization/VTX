#pragma once

#include "app/ecs.hpp"
#include "app/events.hpp"
#include "app/pass/pass_manager.hpp"
#include <renderer/source/mesh.hpp>
#include <util/event_hub.hpp>

namespace VTX::App::Pass
{
	/**
	 * @brief System that update mesh and push to renderer.
	 */
	class MeshUpdater : public IPass, public Renderer::Source::Mesh
	{
	  public:
		/**
		 * @brief Flag that trigger update.
		 */
		static constexpr E_PENDING_UPDATE UPDATE_TRIGGERS = E_PENDING_UPDATE::PASSES;

		/**
		 * @brief Constructor.
		 */
		MeshUpdater();
		~MeshUpdater() override;

		/**
		 * @brief Update the renderer with pending changes.
		 */
		void update( const float, const float ) noexcept {}

		/**
		 * @brief Implementation of the mesh source interface.
		 */
		const Core::Struct::Mesh & mesh( Renderer::Source::Key ) const override;

	  private:
		/**
		 * @brief Push mesh data to renderer.
		 */
		void _onMeshLoad( const Events::MeshLoad & );
		void _onUpdateTransform( Registry &, Entity );
		void _onDestroyMesh( Registry &, Entity );

		/**
		 * @brief Connections.
		 */
		Util::EventHub::ScopedConnection _meshLoadConnection;
		Util::EventHub::ScopedConnection _transformUpdatedConnection;
		Util::EventHub::ScopedConnection _meshDestroyedConnection;
	};
} // namespace VTX::App::Pass
