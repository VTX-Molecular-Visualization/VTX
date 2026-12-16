#pragma once

#include "ui/qt/widget/transform.hpp"
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <app/ecs.hpp>
#include <core/struct/topology.hpp>
#include <string>
#include <util/event_hub.hpp>
#include <vector>

namespace VTX::UI::QT::Widget
{
	/**
	 * @brief Widget displaying the current selection.
	 */
	class Selection : public QWidget
	{
	  public:
		/**
		 * @brief Constructor.
		 */
		Selection( QWidget * p_parent = nullptr );

	  private:
		/**
		 * @brief Main layout.
		 */
		QPointer<QVBoxLayout> _layout;

		/**
		 * @brief List of select items.
		 */
		QPointer<QListWidget> _list;

		/**
		 * @brief Display all full selected system transforms.
		 */
		QPointer<Widget::Transform> _transform;

		/**
		 * @brief Name edition.
		 */
		QPointer<QPlainTextEdit> _textName;

		/**
		 * @brief Currently selected entities.
		 */
		std::vector<Entity> _entities;

		struct PropertyField
		{
			QPointer<QLineEdit>			edit;
			Core::Struct::E_SYSTEM_ITEM scope;
			Index						index;
			std::string					name;
		};

		Entity					   _propertySystem = InvalidEntity;
		std::vector<PropertyField> _propertyFields;

		void _addPropertyGroup( const QString &, Entity, Core::Struct::E_SYSTEM_ITEM, Index );

		/**
		 * @brief Molecule panel: a fixed number of button slots, paginated with previous/next arrows.
		 * Slots are kept (hidden, size retained) on partial pages so the panel never changes size.
		 */
		static constexpr int MOLECULES_PER_PAGE = 6;

		/**
		 * @brief A molecule touched by the selection, by index in its system's molecule list.
		 * Resolved again at use time, so a stale entry can't dangle.
		 */
		struct MoleculeEntry
		{
			Entity system;
			size_t index;
		};
		std::vector<MoleculeEntry>		   _moleculeEntries;
		bool							   _moleculeMultiSystem = false; // Prefix labels with the system name.
		int								   _moleculePage		= 0;	 // 0-based, displayed as 1-based.
		int								   _moleculePageCount = 0;
		struct MoleculeSlot
		{
			QPointer<QWidget>	  row;			  // Shown/hidden as a whole, size retained when hidden.
			QPointer<QPushButton> selectButton; // Selects the molecule.
			QPointer<QPushButton> orientButton; // Orients the camera on the molecule, without selecting it.
		};
		std::vector<MoleculeSlot>		   _moleculeSlots;
		QPointer<QLabel>				   _moleculePageLabel;
		QPointer<QPushButton>			   _moleculePreviousButton;
		QPointer<QPushButton>			   _moleculeNextButton;

		/**
		 * @brief Display, as clickable buttons, every molecule with at least one selected atom, in all selected
		 * systems. Systems without bond-based molecule information (Molecules::noBonds == true) are skipped.
		 */
		void _addMoleculeGroup();

		/**
		 * @brief Fill the molecule button slots with the given (0-based) page and update the navigation.
		 */
		void _setMoleculePage( int );

		/**
		 * @brief Get the molecule displayed in the given slot of the current page, or nullptr.
		 */
		const Core::Struct::IndexRangeList * _slotMolecule( int, Entity & ) const;
		void _propertyUpdated( Registry &, Entity );

		/**
		 * @brief Transform updated.
		 */
		void _transformUpdated( Registry &, Entity );

		/**
		 * @brief Metadata updated.
		 */
		void _metadataUpdated( Registry &, Entity );

		/**
		 * @brief Refresh from app.
		 */
		VTX::Util::EventHub::ScopedConnection _connTransformChanged;
		VTX::Util::EventHub::ScopedConnection _connMetadataChanged;
		VTX::Util::EventHub::ScopedConnection _connPropertyChanged;
	};
} // namespace VTX::UI::QT::Widget
