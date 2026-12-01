#pragma once

#include "ui/qt/dock_widget/base_dock_widget.hpp"
#include "ui/qt/events.hpp"
#include "ui/qt/widget/tree/camera.hpp"
#include "ui/qt/widget/tree/color_layout_presets.hpp"
#include "ui/qt/widget/tree/graphics_config_presets.hpp"
#include "ui/qt/widget/tree/meshes.hpp"
#include "ui/qt/widget/tree/representation_presets.hpp"
#include "ui/qt/widget/tree/scripts.hpp"
#include "ui/qt/widget/tree/system.hpp"
#include "ui/qt/widget/tree/trajectory_player.hpp"
#include <QComboBox>
#include <QPointer>
#include <QTimer>
#include <ui/qt/widget/thread.hpp>
#include <util/event_hub.hpp>
#include <util/thread/base_thread.hpp>

namespace VTX::UI::QT::DockWidget
{

	/**
	 * @brief Display a tree widget with loaded systems.
	 * TODO: add searchbar with QSortFilterProxyModel.
	 * TODO: add option to sync tree expand with selection model.
	 */
	class Scene : public BaseDockWidget<Scene>
	{
	  public:
		/**
		 * @brief Constructor.
		 */
		Scene( QWidget * p_parent );

	  private:
		/**
		 * @brief Trajoectory players trees.
		 */
		std::unordered_map<Entity, QPointer<Widget::Tree::TrajectoryPlayer>> _mapTrajTreeWidgets;

		QPointer<Widget::Tree::GraphicsConfigPresets> _treeGraphicsConfigPresets;
		QPointer<Widget::Tree::ColorLayoutPresets>	  _treeColorLayoutPresets;
		QPointer<Widget::Tree::RepresentationPresets> _treeRepresentationPresets;
		QPointer<Widget::Tree::Scripts>				  _treeScripts;
		QPointer<Widget::Tree::Camera>				  _treeCamera;
		QPointer<Widget::Tree::Meshes>				  _treeMeshes;

		/**
		 * @brief System trees.
		 */
		std::unordered_map<Entity, QPointer<Widget::Tree::System>> _mapSystemTreeWidgets;

		/**
		 * @brief Counter to alternate tree hints.
		 */
		uint _systemTreeCount = 0;

		/**
		 * @brief Thread widgets.
		 */
		std::unordered_map<Util::Thread::ID, QPointer<Widget::Thread>> _mapThreadWidgets;

		/**
		 * @brief Custom spacer to fill empty space.
		 */
		QPointer<QWidget> _filler;

		/**
		 * @brief Add tree when camera is constructed.
		 */
		void _onCameraConstruct( Registry &, Entity );

		/**
		 * @brief Add tree when system is loaded.
		 */
		void _onSystemLoad( const App::Events::SystemLoad & );

		/**
		 * @brief Remove tree when system is removed.
		 */
		void _onSystemDestroy( Registry &, Entity );

		/**
		 * @brief Update visibility.
		 */
		void _onUpdateVisibility( Registry &, Entity p_e );

		/**
		 * @brief Update selection.
		 */
		void _onUpdateSelection( Registry &, Entity p_e );

		/**
		 * @brief Lock or unlock selection.
		 */
		void _onSelectionLocked( const Events::SelectionLocked & );

		/**
		 * @brief Update current system trees display mode.
		 */
		void _onTreeViewModeChanged( const Events::TreeViewModeChanged & );

		/**
		 * @brief Called when a trajectory is added to any system.
		 */
		void _onTrajectoryCreated( Registry &, Entity p_entity );

		/**
		 * @brief Called when a trajectory is removed from any system.
		 */
		void _onTrajectoryDestroyed( Registry &, Entity p_entity );

		/**
		 * @brief Add or update thread widget.
		 */
		void _onThreadProgress( const App::Events::ThreadProgress & );

		/**
		 * @brief Remove thread widget.
		 */
		void _onThreadTerminated( const App::Events::ThreadTerminated & );

		VTX::Util::EventHub::ScopedConnection _cameraConstructedConnection;
		VTX::Util::EventHub::ScopedConnection _systemLoadConnection;
		VTX::Util::EventHub::ScopedConnection _systemDestroyedConnection;
		VTX::Util::EventHub::ScopedConnection _visibilityUpdatedConnection;
		VTX::Util::EventHub::ScopedConnection _selectionUpdatedConnection;
		VTX::Util::EventHub::ScopedConnection _trajectoryCreatedConnection;
		VTX::Util::EventHub::ScopedConnection _trajectoryDestroyedConnection;
		VTX::Util::EventHub::ScopedConnection _selectionLockedConnection;
		VTX::Util::EventHub::ScopedConnection _treeViewModeChangedConnection;
		VTX::Util::EventHub::ScopedConnection _threadProgressConnection;
		VTX::Util::EventHub::ScopedConnection _threadTerminatedConnection;
	};

} // namespace VTX::UI::QT::DockWidget
