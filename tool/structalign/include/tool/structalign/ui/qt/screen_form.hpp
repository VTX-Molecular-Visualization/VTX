#pragma once

#include <QPointer>
#include <util/ecs.hpp>
#include <util/event_hub.hpp>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QWidget;

namespace VTX::App::Events
{
	struct SystemLoad;
	struct SystemDestroyed;
} // namespace VTX::App::Events

namespace VTX::Tool::Structalign
{
	struct StructureAlignmentParameters;
}

namespace VTX::Tool::Structalign::ui
{
	// Form allowing the user to pick the static and mobile systems of a structural alignment.
	// Invariants maintained by this class :
	// - Both comboboxes are disabled while fewer than two systems are loaded, and the parameters then hold
	//   InvalidEntity.
	// - Otherwise, the two comboboxes always hold two different systems. Picking in one combobox the system held by
	//   the other swaps their values.
	// The bound StructureAlignmentParameters object is kept in sync with the UI at all time.
	class ScreenForms
	{
	  public:
		ScreenForms() = delete;
		ScreenForms( QWidget * p_parent, StructureAlignmentParameters & p_parameters );

		// Event connections capture `this`: the object must stay put.
		ScreenForms( const ScreenForms & )			   = delete;
		ScreenForms & operator=( const ScreenForms & ) = delete;
		ScreenForms( ScreenForms && )				   = delete;
		ScreenForms & operator=( ScreenForms && )	   = delete;
		~ScreenForms()								   = default;

	  private:
		StructureAlignmentParameters * _parameters = nullptr;

		QPointer<QComboBox>	  _cbStatic;
		QPointer<QComboBox>	  _cbMobile;
		QPointer<QCheckBox>	  _chkStaticWater;
		QPointer<QCheckBox>	  _chkMobileWater;
		QPointer<QPushButton> _buttonStart;
		QPointer<QLabel>	  _dynamicMessage;

		Util::EventHub::ScopedConnection _systemLoadConnection;
		Util::EventHub::ScopedConnection _systemDestroyedConnection;
		Util::EventHub::ScopedConnection _metadataUpdatedConnection;

		void _setupUi( QWidget * p_parent );
		void _setupSlots();

		// Fill both comboboxes with every currently loaded system.
		void _populate();
		// Put the form in its default state given the current amount of systems.
		void _applyDefaultSelection();
		// Called when the user changes the value of p_changed. Swaps values with p_other if needed.
		void _onSelectionChanged( QComboBox & p_changed, QComboBox & p_other, Entity & p_previousValue );
		// Copy combobox values into the parameters.
		void _syncParameters();

		void _onSystemLoad( const App::Events::SystemLoad & );
		void _onSystemDestroyed( const App::Events::SystemDestroyed & );
		void _onMetadataUpdate( Registry &, Entity );
		void _onAlignButtonPushed();
	};
} // namespace VTX::Tool::Structalign::ui
