#pragma once

#include "app/ecs.hpp"
#include "app/events.hpp"
#include "app/pass/pass_manager.hpp"
#include <renderer/source/system.hpp>
#include <util/event_hub.hpp>

namespace VTX::App::Pass
{
	/**
	 * @brief System that update system and push to renderer.
	 */
	class SystemUpdater : public IPass, public Renderer::Source::System
	{
	  public:
		/**
		 * @brief Flag that trigger update.
		 */
		static constexpr E_PENDING_UPDATE UPDATE_TRIGGERS = E_PENDING_UPDATE::PASSES;

		/**
		 * @brief Constructor.
		 */
		SystemUpdater();
		~SystemUpdater() override;

		/**
		 * @brief Update the renderer with pending changes.
		 */
		void update( const float, const float ) noexcept {}

		/**
		 * @brief  Implementation of the system source interface.
		 */
		const Core::Struct::Topology & topology( Renderer::Source::Key ) const override;
		Util::Math::Range<UID32>	   atomUids( Renderer::Source::Key ) const override;
		Util::Math::Range<UID32>	   residueUids( Renderer::Source::Key ) const override;
		const Util::Math::BitSet &	   visibility( Renderer::Source::Key ) const override;
		const Util::Math::BitSet &	   selection( Renderer::Source::Key ) const override;

		void visitPositions( Renderer::Source::Key, const PositionVisitor & ) const override;
		void forEachRepresentationRange( Renderer::Source::Key, const RepresentationVisitor & ) const override;
		void fillAtomColors( Renderer::Source::Key, std::span<Renderer::PaletteIndex> ) const override;
		void fillResidueColors( Renderer::Source::Key, std::span<Renderer::PaletteIndex> ) const override;

	  private:
		/**
		 * @brief Push system data to renderer.
		 */
		void _onSystemLoad( const Events::SystemLoad & );
		void _onDestroySystem( Registry &, Entity );

		/**
		 * @brief Update system data in renderer when components are updated.
		 */
		void _onUpdateTransform( Registry &, Entity );
		void _onUpdateTopology( Registry &, Entity );
		void _onUpdateVisibility( Registry &, Entity );
		void _onUpdateSelection( Registry &, Entity );
		void _onUpdateRepresentation( Registry &, Entity );
		void _onUpdateColor( Registry &, Entity );
		void _onUpdateProperty( Registry &, Entity );

		/**
		 * @brief Push trajectory frame to renderer.
		 */
		void _onTrajectoryCurrentFrameChange( const Events::TrajectoryCurrentFrameChange & );

		/**
		 * @brief Push representation preset data to renderer.
		 */
		void _onUpdateRepresentationPreset( Registry &, Entity );
		void _onDestroyRepresentationPreset( Registry &, Entity );

		/**
		 * @brief Connections.
		 */
		Util::EventHub::ScopedConnection _systemLoadConnection;
		Util::EventHub::ScopedConnection _trajectoryFrameChangedConnection;
		Util::EventHub::ScopedConnection _topologyUpdatedConnection;
		Util::EventHub::ScopedConnection _transformUpdatedConnection;
		Util::EventHub::ScopedConnection _visibilityUpdatedConnection;
		Util::EventHub::ScopedConnection _selectionUpdatedConnection;
		Util::EventHub::ScopedConnection _representationUpdatedConnection;
		Util::EventHub::ScopedConnection _colorUpdatedConnection;
		Util::EventHub::ScopedConnection _propertyConstructedConnection;
		Util::EventHub::ScopedConnection _propertyUpdatedConnection;
		Util::EventHub::ScopedConnection _systemDestroyedConnection;
		Util::EventHub::ScopedConnection _representationPresetConstructedConnection;
		Util::EventHub::ScopedConnection _representationPresetUpdatedConnection;
		Util::EventHub::ScopedConnection _representationPresetDestroyedConnection;
	};
} // namespace VTX::App::Pass
