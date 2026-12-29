#include "ui/qt/widget/selection.hpp"
#include "ui/qt/action_registry.hpp"
#include "ui/qt/actions.hpp"
#include "ui/qt/helper.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/style/icons.hpp"
#include "ui/qt/style/style_manager.hpp"
#include <QDesktopServices>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPoint>
#include <QPushButton>
#include <QSignalBlocker>
#include <QUrl>
#include <algorithm>
#include <app/action/camera.hpp>
#include <app/action/property.hpp>
#include <app/action/selection.hpp>
#include <app/action/system.hpp>
#include <app/helper/aabb.hpp>
#include <app/helper/property.hpp>
#include <app/helper/scene.hpp>
#include <app/helper/system.hpp>
#include <app/services.hpp>
#include <app/system/selection.hpp>
#include <cassert>
#include <core/struct/molecule.hpp>
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <io/metadata.hpp>
#include <io/reader.hpp>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <string>
#include <util/action_manager.hpp>
#include <util/chrono.hpp>
#include <util/logger.hpp>

namespace VTX::UI::QT::Widget
{
	namespace
	{
		constexpr int MAX_SELECTION_LIST_LINE_NB = 100;

		/**
		 * @brief Get the molecule at the given index, or nullptr if the system or molecule no longer exists.
		 */
		const Core::Struct::IndexRangeList * _findMolecule( const Entity p_system, const size_t p_index )
		{
			if ( not App::REG().valid( p_system ) )
			{
				return nullptr;
			}
			const auto * const molecules = App::REG().try_get<Core::Struct::Molecules>( p_system );
			if ( molecules == nullptr || p_index >= molecules->molecules.size() )
			{
				return nullptr;
			}
			return &*std::next( molecules->molecules.cbegin(), static_cast<std::ptrdiff_t>( p_index ) );
		}

		void _addSelectionLine( QListWidget & p_list, const QString & p_text )
		{
			if ( p_list.count() < MAX_SELECTION_LIST_LINE_NB )
			{
				p_list.addItem( p_text );
			}
			else if ( p_list.count() == MAX_SELECTION_LIST_LINE_NB )
			{
				p_list.item( MAX_SELECTION_LIST_LINE_NB - 1 )->setText( "..." );
			}
		}
	} // namespace

	void Selection::_addPropertyGroup(
		const QString &					  p_title,
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Index						  p_index
	)
	{
		const std::map<std::string, Core::Struct::PropertyValue> values
			= App::Helper::Property::getValues( p_system, p_scope, p_index );
		if ( values.empty() )
		{
			return;
		}

		auto * const groupBox = Helper::makeQObject<QGroupBox>( p_title, this );
		auto * const layout	  = Helper::makeQObject<QFormLayout>( groupBox );
		layout->setRowWrapPolicy( QFormLayout::WrapAllRows );

		for ( const auto & [ propertyName, value ] : values )
		{
			const std::string name = propertyName;
			auto * const	  edit = Helper::makeQObject<QLineEdit>( Helper::toQString( value ), groupBox );
			layout->addRow( QString::fromStdString( name ), edit );

			connect(
				edit,
				&QLineEdit::editingFinished,
				this,
				[ edit, p_system, p_scope, p_index, name ]()
				{
					if ( not edit->isModified() )
					{
						return;
					}
					edit->setModified( false );

					const std::optional<Core::Struct::PropertyValue> current
						= App::Helper::Property::getValue( p_system, p_scope, p_index, name );
					if ( not current )
					{
						return;
					}

					const std::optional<Core::Struct::PropertyValue> value
						= Helper::toPropertyValue( edit->text(), *current );
					if ( not value )
					{
						VTX_ERROR( "Invalid value \"{}\" for property \"{}\"", edit->text().toStdString(), name );
						edit->setText( Helper::toQString( *current ) );
						return;
					}

					App::ACTION().execute<App::Action::Property::SetValue>( p_system, p_scope, p_index, name, *value );
				}
			);

			_propertyFields.push_back( PropertyField { edit, p_scope, p_index, name } );
		}

		_layout->addWidget( groupBox );
	}

	void Selection::_addMoleculeGroup()
	{
		/*
		For now, the job is being done synchronously, as data from the register shouldn't be red and copies are
		expensive.
		*/

		// Collect every molecule with at least one selected atom, system by system (_entities is in display order).
		Entity firstSystem = InvalidEntity;
		for ( const Entity entity : _entities )
		{
			const auto * const molecules = App::REG().try_get<Core::Struct::Molecules>( entity );
			const auto * const selection = App::REG().try_get<App::System::Selection>( entity );
			if ( molecules == nullptr || selection == nullptr || molecules->noBonds )
			{
				continue;
			}
			const size_t entryCountBefore = _moleculeEntries.size();

			// An optmization if the system is fully selected
			if ( selection->atoms.all() )
			{
				for ( size_t it_molIndex = 0; it_molIndex < molecules->molecules.size(); it_molIndex++ )
				{
					_moleculeEntries.push_back( MoleculeEntry { entity, it_molIndex } );
				}
			}
			else
			{
				size_t index = 0;
				for ( const Core::Struct::IndexRangeList & it_molecule : molecules->molecules )
				{
					// Word-level bit test: cheap even for large water boxes.
					if ( selection->atoms.any( it_molecule ) )
					{
						_moleculeEntries.push_back( MoleculeEntry { entity, index } );
					}
					++index;
				}
			}

			if ( _moleculeEntries.size() > entryCountBefore )
			{
				if ( firstSystem == InvalidEntity )
				{
					firstSystem = entity;
				}
				else
				{
					_moleculeMultiSystem = true;
				}
			}
		}

		if ( _moleculeEntries.empty() )
		{
			return;
		}

		const size_t moleculeCount = _moleculeEntries.size();
		_moleculePageCount = static_cast<int>( ( moleculeCount + MOLECULES_PER_PAGE - 1 ) / MOLECULES_PER_PAGE );

		auto * const groupBox = Helper::makeQObject<QGroupBox>(
			QString( "Molecules (%1)" ).arg( Helper::formatNumber( moleculeCount ) ), this
		);
		auto * const layout = Helper::makeQObject<QVBoxLayout>( groupBox );

		// Fixed slots (one row each), reused by every page. Hidden rows keep their space so the panel never shrinks.
		const int slotCount = static_cast<int>( std::min<size_t>( moleculeCount, MOLECULES_PER_PAGE ) );
		for ( int it_slot = 0; it_slot < slotCount; ++it_slot )
		{
			MoleculeSlot moleculeSlot;

			moleculeSlot.row	   = Helper::makeQObject<QWidget>( groupBox );
			auto * const rowLayout = Helper::makeQObject<QHBoxLayout>( moleculeSlot.row.data() );
			QSizePolicy	 rowPolicy = moleculeSlot.row->sizePolicy();
			rowLayout->setContentsMargins( 0, 0, 0, 0 );
			rowPolicy.setRetainSizeWhenHidden( true );
			moleculeSlot.row->setSizePolicy( rowPolicy );

			moleculeSlot.selectButton = Helper::makeQObject<QPushButton>( moleculeSlot.row.data() );
			rowLayout->addWidget( moleculeSlot.selectButton, 1 );

			// Small square button, as tall as the select button.
			moleculeSlot.orientButton = Helper::makeQObject<QPushButton>( moleculeSlot.row.data() );
			moleculeSlot.orientButton->setIcon( STYLE().iconFromCodepoint( Style::Icons::CAMERA_ORIENT ) );
			moleculeSlot.orientButton->setToolTip( "Orient to the molecule" );
			const int side = moleculeSlot.selectButton->sizeHint().height();
			moleculeSlot.orientButton->setFixedSize( side, side );
			rowLayout->addWidget( moleculeSlot.orientButton );

			layout->addWidget( moleculeSlot.row );

			// Molecules are resolved at click time from the current page.
			connect(
				moleculeSlot.selectButton,
				&QPushButton::clicked,
				this,
				[ this, it_slot ]()
				{
					if ( UI_ACTIONS().isChecked( Action::Selection::LOCK ) )
					{
						return;
					}
					Entity								 system	  = InvalidEntity;
					const Core::Struct::IndexRangeList * molecule = _slotMolecule( it_slot, system );
					if ( molecule == nullptr )
					{
						return;
					}
					App::ACTION().execute<App::Action::Selection::SetSelected>(
						system, Core::Struct::E_SYSTEM_ITEM::ATOM, *molecule
					);
				}
			);

			connect(
				moleculeSlot.orientButton,
				&QPushButton::clicked,
				this,
				[ this, it_slot ]()
				{
					Entity								 system	  = InvalidEntity;
					const Core::Struct::IndexRangeList * molecule = _slotMolecule( it_slot, system );
					if ( molecule == nullptr )
					{
						return;
					}

					try
					{
						// AABB is computed in system local space: bring it to world space, as Orient on selection does.
						const Util::Math::AABB localAABB
							= App::Helper::AABB::get( system, Core::Struct::E_SYSTEM_ITEM::ATOM, *molecule );
						if ( not localAABB.isValid() )
						{
							return;
						}
						const auto & transform = App::REG().get<Util::Math::Transform>( system );
						App::ACTION().execute<App::Action::Camera::Orient>( localAABB.transformed( transform ) );
					}
					catch ( const std::exception & p_e )
					{
						VTX_ERROR( "Cannot orient to the molecule: {}", p_e.what() );
					}
				}
			);

			_moleculeSlots.push_back( std::move( moleculeSlot ) );
		}

		// Pagination: < x/MAX >
		auto * const navigation		  = Helper::makeQObject<QWidget>( groupBox );
		auto * const navigationLayout = Helper::makeQObject<QHBoxLayout>( navigation );
		navigationLayout->setContentsMargins( 0, 0, 0, 0 );

		_moleculePreviousButton = Helper::makeQObject<QPushButton>( navigation );
		_moleculePreviousButton->setIcon( STYLE().iconFromCodepoint( Style::Icons::PREVIOUS ) );
		_moleculePreviousButton->setToolTip( "Previous page" );

		_moleculePageLabel = Helper::makeQObject<QLabel>( navigation );
		_moleculePageLabel->setAlignment( Qt::AlignCenter );

		_moleculeNextButton = Helper::makeQObject<QPushButton>( navigation );
		_moleculeNextButton->setIcon( STYLE().iconFromCodepoint( Style::Icons::NEXT ) );
		_moleculeNextButton->setToolTip( "Next page" );

		navigationLayout->addStretch();
		navigationLayout->addWidget( _moleculePreviousButton );
		navigationLayout->addWidget( _moleculePageLabel );
		navigationLayout->addWidget( _moleculeNextButton );
		navigationLayout->addStretch();
		layout->addWidget( navigation );

		connect(
			_moleculePreviousButton, &QPushButton::clicked, this, [ this ]() { _setMoleculePage( _moleculePage - 1 ); }
		);
		connect(
			_moleculeNextButton, &QPushButton::clicked, this, [ this ]() { _setMoleculePage( _moleculePage + 1 ); }
		);

		_layout->addWidget( groupBox );
		_setMoleculePage( 0 );
	}

	void Selection::_setMoleculePage( const int p_page )
	{
		if ( _moleculePageCount == 0 )
		{
			return;
		}

		_moleculePage			= std::clamp( p_page, 0, _moleculePageCount - 1 );
		const size_t firstEntry = static_cast<size_t>( _moleculePage ) * MOLECULES_PER_PAGE;

		// Entries of one system are sorted by index: keep a list iterator per run instead of walking from begin().
		Entity													  currentSystem = InvalidEntity;
		std::vector<Core::Struct::IndexRangeList>::const_iterator currentMolecule;
		size_t													  itIndex = 0;

		for ( size_t it_slot = 0; it_slot < _moleculeSlots.size(); ++it_slot )
		{
			const MoleculeSlot & moleculeSlot = _moleculeSlots[ it_slot ];
			if ( moleculeSlot.row == nullptr || moleculeSlot.selectButton == nullptr )
			{
				continue;
			}

			const size_t entryIndex = firstEntry + it_slot;
			if ( entryIndex >= _moleculeEntries.size()
				 || not App::REG().valid( _moleculeEntries[ entryIndex ].system ) )
			{
				moleculeSlot.row->setVisible( false );
				continue;
			}

			const MoleculeEntry & entry		= _moleculeEntries[ entryIndex ];
			const auto * const	  molecules = App::REG().try_get<Core::Struct::Molecules>( entry.system );
			if ( molecules == nullptr || entry.index >= molecules->molecules.size() )
			{
				moleculeSlot.row->setVisible( false );
				continue;
			}

			if ( entry.system != currentSystem || entry.index < itIndex )
			{
				currentSystem	= entry.system;
				currentMolecule = molecules->molecules.cbegin();
				itIndex			= 0;
			}
			std::advance( currentMolecule, static_cast<std::ptrdiff_t>( entry.index - itIndex ) );
			itIndex = entry.index;

			const auto & topology = App::REG().get<Core::Struct::Topology>( entry.system );
			QString		 label	  = Helper::moleculeLabel( topology, *currentMolecule );
			if ( _moleculeMultiSystem )
			{
				const auto & metadata = App::REG().get<IO::Metadata>( entry.system );
				label = QString( "%1 - %2" )
							.arg( QString::fromStdString( App::Helper::Scene::getSystemName( metadata ) ), label );
			}

			moleculeSlot.selectButton->setText( label );
			moleculeSlot.selectButton->setToolTip( QString( "Select molecule %1" ).arg( entry.index + 1 ) );
			moleculeSlot.row->setVisible( true );
		}

		_moleculePageLabel->setText( QString( "%1/%2" ).arg( _moleculePage + 1 ).arg( _moleculePageCount ) );
		_moleculePreviousButton->setEnabled( _moleculePage > 0 );
		_moleculeNextButton->setEnabled( _moleculePage < _moleculePageCount - 1 );
	}

	const Core::Struct::IndexRangeList * Selection::_slotMolecule( const int p_slot, Entity & p_system ) const
	{
		const size_t entryIndex = static_cast<size_t>( _moleculePage ) * MOLECULES_PER_PAGE + p_slot;
		if ( entryIndex >= _moleculeEntries.size() )
		{
			return nullptr;
		}
		const MoleculeEntry & entry = _moleculeEntries[ entryIndex ];
		p_system					= entry.system;
		return _findMolecule( entry.system, entry.index );
	}

	Selection::Selection( QWidget * const p_parent ) : QWidget( p_parent )
	{
		const Util::ScopedChrono timer( "QT::Widget::Selection::Selection" );

		using namespace App;
		using namespace Core::Struct;

		_layout = Helper::makeQObject<QVBoxLayout>( this );
		_layout->setContentsMargins( 0, 0, 0, 0 );
		setLayout( _layout );

		_list = Helper::makeQObject<QListWidget>( this );
		_layout->addWidget( _list );

		auto &	   reg					= REG();
		const auto entities				= reg.view<App::System::Selection>();
		Entity	   editableSystemEntity = InvalidEntity;
		Entity	   selectedSystemEntity = InvalidEntity;
		Index	   selectedSystemCount	= 0;

		for ( const Entity entity : entities )
		{
			const auto & selection = reg.get<App::System::Selection>( entity );
			if ( selection.atoms.none() )
			{
				continue;
			}

			selectedSystemEntity = entity;
			selectedSystemCount++;
			if ( App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::SYSTEM } )
				 == App::System::E_SELECTION_STATE::FULL )
			{
				editableSystemEntity = entity;
			}
		}

		const bool showEditableSystemFields = selectedSystemCount == 1 && editableSystemEntity != InvalidEntity;

		if ( showEditableSystemFields )
		{
			const auto & metadata  = reg.get<IO::Metadata>( editableSystemEntity );
			const auto & transform = reg.get<Util::Math::Transform>( editableSystemEntity );

			// Name.
			_textName = Helper::makeQObject<QPlainTextEdit>( QString::fromStdString( metadata.name ), this );
			_textName->setPlaceholderText( "No name" );
			_textName->setLineWrapMode( QPlainTextEdit::WidgetWidth );
			_textName->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Fixed );
			_textName->setFixedHeight( _textName->fontMetrics().lineSpacing() * 4 );
			_layout->addWidget( _textName );

			connect(
				_textName,
				&QPlainTextEdit::textChanged,
				this,
				[ this, editableSystemEntity ]()
				{
					App::ACTION().execute<App::Action::System::SetName>(
						editableSystemEntity, _textName->toPlainText().toStdString()
					);
				}
			);

			// PDB.
			_layout->addWidget(
				Helper::makeQObject<QLabel>(
					QString( "PDB: %1" ).arg( QString::fromStdString( metadata.pdbIDCode ) ), this
				)
			);

			// Path.
			const QUrl parentFolderUrl
				= QUrl::fromLocalFile( QString::fromStdString( metadata.path.parent_path().string() ) );
			auto * labelFile = Helper::makeQObject<QLabel>(
				QString( "File: %1" ).arg( QString::fromStdString( metadata.path.filename().string() ) ), this
			);
			labelFile->setWordWrap( true );
			labelFile->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
			labelFile->setToolTip( QString::fromStdString( metadata.path.generic_string() ) );
			labelFile->setCursor( Qt::WhatsThisCursor );
			labelFile->setContextMenuPolicy( Qt::CustomContextMenu );
			connect(
				labelFile,
				&QLabel::customContextMenuRequested,
				this,
				[ labelFile, parentFolderUrl ]( const QPoint & p_pos )
				{
					QMenu menu( labelFile );
					menu.addAction(
						"Show in explorer",
						labelFile,
						[ parentFolderUrl ]() { QDesktopServices::openUrl( parentFolderUrl ); }
					);
					menu.exec( labelFile->mapToGlobal( p_pos ) );
				}
			);
			_layout->addWidget( labelFile );

			// Transform.
			auto * groupBoxTransform = Helper::makeQObject<QGroupBox>( "Transform", this );
			auto * layout			 = Helper::makeQObject<QVBoxLayout>( groupBoxTransform );

			_transform
				= Helper::makeQObject<Transform>( this, Transform::E_FLAG::POSITION | Transform::E_FLAG::ROTATION );
			_transform->setTransform( transform );

			connect(
				_transform,
				&Transform::positionChanged,
				[ editableSystemEntity ]( const Vec3f & p_position )
				{ App::ACTION().execute<App::Action::System::SetPosition>( editableSystemEntity, p_position ); }
			);
			connect(
				_transform,
				&Transform::rotationChanged,
				[ editableSystemEntity ]( const Quatf & p_rotation )
				{ App::ACTION().execute<App::Action::System::SetRotation>( editableSystemEntity, p_rotation ); }
			);
			connect(
				_transform,
				&Transform::scaleChanged,
				[ editableSystemEntity ]( const Vec3f & p_scale )
				{ App::ACTION().execute<App::Action::System::SetScale>( editableSystemEntity, p_scale ); }
			);

			layout->addWidget( _transform );
			_layout->addWidget( groupBoxTransform );
		}

		bool  onlySystemsFullySelected = true;
		Index countSystem			   = 0;
		Index countChain			   = 0;
		Index countResidue			   = 0;
		Index countAtom				   = 0;

		// Add selected items.
		// TODO: optimize.
		for ( auto entity : entities )
		{
			const auto & topology  = reg.get<Core::Struct::Topology>( entity );
			const auto & selection = reg.get<App::System::Selection>( entity );
			if ( selection.atoms.none() )
			{
				continue;
			}

			_entities.push_back( entity );

			const auto & metadata = reg.get<IO::Metadata>( entity );

			const QString systemName = QString::fromStdString( App::Helper::Scene::getSystemName( metadata ) );

			const auto systemState = App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::SYSTEM } );
			onlySystemsFullySelected &= systemState == App::System::E_SELECTION_STATE::FULL;
			if ( systemState == App::System::E_SELECTION_STATE::FULL )
			{
				countSystem++;
				countChain += topology.getChainCount();
				countResidue += topology.getResidueCount();
				countAtom += topology.getAtomCount();

				_addSelectionLine( *_list, systemName );

				continue;
			}
			else if ( systemState == App::System::E_SELECTION_STATE::NONE )
			{
				continue;
			}
			countSystem++;

			// Chains.
			for ( Index chain = 0; chain < topology.getChainCount(); ++chain )
			{
				const QString chainName = QString::fromStdString( topology.getChainName( chain ) );
				const auto	  chainState
					= App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::CHAIN, chain } );
				if ( chainState == App::System::E_SELECTION_STATE::FULL )
				{
					countChain++;
					countResidue += topology.getChainResidueCount( chain );
					countAtom += topology.getChainAtomCount( chain );
					_addSelectionLine( *_list, systemName + "/" + chainName );
					continue;
				}
				else if ( chainState == App::System::E_SELECTION_STATE::NONE )
				{
					continue;
				}
				countChain++;

				// Residues.
				for ( Index residue : topology.getChainResidueRange( chain ) )
				{
					const Index	  originalResidueId = topology.getResidueOriginalId( residue );
					const QString residueName		= QString::fromStdString( topology.getResidueName( residue ) )
													  + QString::number( originalResidueId );
					const auto	  residueState
						= App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::RESIDUE, residue } );
					if ( residueState == App::System::E_SELECTION_STATE::FULL )
					{
						countResidue++;
						countAtom += topology.getResidueAtomCount( residue );
						_addSelectionLine( *_list, systemName + "/" + chainName + "/" + residueName );
						continue;
					}
					else if ( residueState == App::System::E_SELECTION_STATE::NONE )
					{
						continue;
					}
					countResidue++;

					// Atoms.
					for ( Index atom : topology.getResidueAtomRange( residue ) )
					{
						if ( App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::ATOM, atom } )
							 == App::System::E_SELECTION_STATE::FULL )
						{
							countAtom++;
							auto originalIndex = topology.getAtomOriginalIndex( atom );
							_addSelectionLine(
								*_list,
								systemName + "/" + chainName + "/" + residueName + "/"
									+ QString::fromStdString( topology.getAtomName( atom ) )
									+ ( originalIndex ? QString( ":%1" ).arg( originalIndex.value() ) : "" )
							);
						}
					}
				}
			}
		}

		// Display counters.
		if ( countSystem > 1 )
		{
			_layout->addWidget(
				Helper::makeQObject<QLabel>(
					QString( "Systems: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countSystem ) ), this
				)
			);
		}
		_layout->addWidget(
			Helper::makeQObject<QLabel>(
				QString( "Chains: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countChain ) ), this
			)
		);
		_layout->addWidget(
			Helper::makeQObject<QLabel>(
				QString( "Residues: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countResidue ) ), this
			)
		);
		_layout->addWidget(
			Helper::makeQObject<QLabel>(
				QString( "Atoms: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countAtom ) ), this
			)
		);

		if ( onlySystemsFullySelected
			 or countAtom < 10000 ) // Arbitrarily deactivating molecule data gathering for
									// big selections to avoid main loop freeze. Maybe this should be made a setting ?
		{
			// Molecules touched by the selection, in every selected system.
			_addMoleculeGroup();
		}

		// Properties.
		if ( selectedSystemCount == 1 && reg.all_of<Core::Struct::Property>( selectedSystemEntity ) )
		{
			const auto & topology  = reg.get<Core::Struct::Topology>( selectedSystemEntity );
			const auto & atoms	   = reg.get<App::System::Selection>( selectedSystemEntity ).atoms;
			const size_t atomCount = atoms.count();
			const Index	 firstAtom = static_cast<Index>( *atoms.begin() );
			const Index	 residue   = topology.getAtomResidueIndex( firstAtom );

			_propertySystem = selectedSystemEntity;

			if ( atomCount == 1 )
			{
				_addPropertyGroup( "Atom properties", selectedSystemEntity, E_SYSTEM_ITEM::ATOM, firstAtom );
			}

			if ( atomCount == topology.getResidueAtomCount( residue )
				 && atoms.test( topology.getResidueAtomRange( residue ) ) )
			{
				_addPropertyGroup( "Residue properties", selectedSystemEntity, E_SYSTEM_ITEM::RESIDUE, residue );
			}
		}

		// Connect.
		_connTransformChanged
			= App::REG().on_update<Util::Math::Transform>().connect<&Selection::_transformUpdated>( this );
		_connMetadataChanged = App::REG().on_update<IO::Metadata>().connect<&Selection::_metadataUpdated>( this );
		_connPropertyChanged
			= App::REG().on_update<Core::Struct::Property>().connect<&Selection::_propertyUpdated>( this );
	}

	void Selection::_propertyUpdated( Registry &, const Entity p_entity )
	{
		if ( p_entity != _propertySystem )
		{
			return;
		}

		for ( const PropertyField & field : _propertyFields )
		{
			if ( not field.edit || ( field.edit->hasFocus() && field.edit->isModified() ) )
			{
				continue;
			}

			const std::optional<Core::Struct::PropertyValue> value
				= App::Helper::Property::getValue( p_entity, field.scope, field.index, field.name );
			if ( not value )
			{
				continue;
			}

			const QSignalBlocker blocker( field.edit );
			field.edit->setText( Helper::toQString( *value ) );
		}
	}

	void Selection::_transformUpdated( Registry & p_reg, const Entity p_entity )
	{
		if ( not _transform || std::ranges::find( _entities, p_entity ) == _entities.end() )
		{
			return;
		}

		const QSignalBlocker blocker( _transform );
		const auto &		 transform = p_reg.get<Util::Math::Transform>( p_entity );
		_transform->setTransform( transform );
	}

	void Selection::_metadataUpdated( Registry & p_reg, const Entity p_entity )
	{
		if ( not _textName || std::ranges::find( _entities, p_entity ) == _entities.end() )
		{
			return;
		}

		const auto &  metadata = p_reg.get<IO::Metadata>( p_entity );
		const QString name	   = QString::fromStdString( metadata.name );
		if ( _textName->toPlainText() == name )
		{
			return;
		}

		const QSignalBlocker blocker( _textName );
		_textName->setPlainText( name );
	}
} // namespace VTX::UI::QT::Widget
