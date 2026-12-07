#include "ui/qt/dialog/import_properties.hpp"
#include "ui/qt/helper.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/style/style_manager.hpp"
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVariant>
#include <algorithm>
#include <app/action/property.hpp>
#include <app/ecs.hpp>
#include <app/helper/property.hpp>
#include <app/helper/scene.hpp>
#include <app/services.hpp>
#include <core/struct/topology.hpp>
#include <io/metadata.hpp>
#include <magic_enum/magic_enum.hpp>
#include <optional>
#include <string>
#include <vector>
#include <util/action_manager.hpp>

namespace VTX::UI::QT::Dialog
{
	namespace
	{
		namespace PropertyHelper = App::Helper::Property;

		constexpr int COLUMN_KEY   = 0;
		constexpr int COLUMN_SCOPE = 2;
		constexpr int COLUMN_NAME	= 3;
		constexpr int COLUMN_STATUS = 4;

		// Type to QString.
		QString typeName( const Core::Struct::E_VALUE_TYPE p_type )
		{ return QString::fromUtf8( magic_enum::enum_name( p_type ) ).toLower(); }

		// Set up item, depends on importable children.
		void setupContainer( QTreeWidgetItem & p_item, const bool p_hasEntry )
		{
			if ( p_hasEntry )
			{
				p_item.setFlags( p_item.flags() | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate );
				p_item.setCheckState( COLUMN_KEY, Qt::Unchecked );
			}
			else
			{
				p_item.setDisabled( true );
			}
		}

		// Expand all parents.
		void expandAncestors( const QTreeWidgetItem & p_item )
		{
			for ( QTreeWidgetItem * parent = p_item.parent(); parent != nullptr; parent = parent->parent() )
			{
				parent->setExpanded( true );
			}
		}
	} // namespace

	ImportProperties::ImportProperties( const FilePath & p_path ) : _document( Util::Json::read( p_path ) )
	{
		setWindowTitle( "Import properties" );
		resize( 1000, 600 );

		auto * const layout = Helper::makeQObject<QVBoxLayout>( this );

		auto * const layoutSystem = Helper::makeChildLayout<QHBoxLayout>( *layout );
		layoutSystem->addWidget( Helper::makeQObject<QLabel>( "System", this ) );

		_cbSystem = Helper::makeQObject<QComboBox>( this );

		const auto systems = App::REG().view<IO::Metadata>();
		for ( const auto entity : systems )
		{
			_cbSystem->addItem(
				QString::fromStdString( App::Helper::Scene::getSystemName( systems.get<IO::Metadata>( entity ) ) ),
				QVariant::fromValue( entity )
			);
		}

		layoutSystem->addWidget( _cbSystem.data(), 1 );

		_labelCounts = Helper::makeQObject<QLabel>( this );
		layoutSystem->addWidget( _labelCounts.data() );

		_tree = Helper::makeQObject<QTreeWidget>( this );
		_tree->setHeaderLabels( { "Key", "Content", "Scope", "Name", "Status" } );
		_tree->setEditTriggers( QAbstractItemView::NoEditTriggers );
		QHeaderView * const header = _tree->header();
		header->setStretchLastSection( false );
		header->setSectionResizeMode( QHeaderView::ResizeToContents );
		header->setSectionResizeMode( COLUMN_SCOPE, QHeaderView::Fixed );
		header->setSectionResizeMode( COLUMN_NAME, QHeaderView::Stretch );
		layout->addWidget( _tree.data() );

		auto * const buttonBox = Helper::makeQObject<QDialogButtonBox>(
			QDialogButtonBox::StandardButton::Ok | QDialogButtonBox::StandardButton::Cancel, this
		);
		_buttonImport = buttonBox->button( QDialogButtonBox::StandardButton::Ok );
		_buttonImport->setText( "Import" );
		layout->addWidget( buttonBox );

		if ( _document.is_object() )
		{
			for ( const auto & [ key, value ] : _document.items() )
			{
				_addNode(
					_tree->invisibleRootItem(),
					QString::fromStdString( key ),
					value,
					Util::Json::Document::json_pointer() / key
				);
			}
		}
		else
		{
			_addNode( _tree->invisibleRootItem(), "(root)", _document, Util::Json::Document::json_pointer() );
		}

		std::vector<Util::Json::FieldPath> fieldPaths;
		fieldPaths.reserve( _entries.size() );
		for ( const Entry & entry : _entries )
		{
			fieldPaths.push_back( entry.fieldPath );
		}
		const std::vector<std::string> names = PropertyHelper::getNames( fieldPaths );
		for ( size_t i = 0; i < _entries.size(); ++i )
		{
			const QSignalBlocker blocker( _entries[ i ].editName );
			_entries[ i ].editName->setText( QString::fromStdString( names[ i ] ) );
		}

		_refresh();

		connect( buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept );
		connect( buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject );
		connect( this, &QDialog::accepted, this, [ this ]() { _import(); } );
		connect( _cbSystem.data(), &QComboBox::currentIndexChanged, this, [ this ]() { _refresh(); } );
		connect(
			_tree.data(),
			&QTreeWidget::itemChanged,
			this,
			[ this ]()
			{
				_updateImportButton();
				_updateStatus();
			}
		);
	}

	// Recursive.
	bool ImportProperties::_addNode(
		QTreeWidgetItem * const					   p_parent,
		const QString &							   p_key,
		const Util::Json::Document &			   p_value,
		const Util::Json::Document::json_pointer & p_pointer
	)
	{
		// Array of values: ok.
		if ( Util::Json::isValueArray( p_value ) )
		{
			return _addEntry( p_parent, p_key, p_value, Util::Json::FieldPath { p_pointer, std::nullopt } );
		}

		// Array of objects: ok if each object has a value field.
		if ( Util::Json::isObjectArray( p_value ) )
		{
			auto * const item
				= new QTreeWidgetItem( p_parent, { p_key, QString( "objects[%1]" ).arg( p_value.size() ) } );

			bool hasEntry = false;
			for ( const std::string & field : Util::Json::getObjectFields( p_value ) )
			{
				if ( Util::Json::isValueField( p_value, field ) )
				{
					const Util::Json::FieldPath fieldPath { p_pointer, field };
					hasEntry = _addEntry( item, QString::fromStdString( field ), p_value, fieldPath ) || hasEntry;
				}
				else
				{
					auto * const fieldItem = new QTreeWidgetItem( item, { QString::fromStdString( field ), "nested" } );
					fieldItem->setDisabled( true );
					fieldItem->setToolTip( COLUMN_KEY, "Not importable" );
					fieldItem->setText( COLUMN_STATUS, "Unsupported" );
				}
			}

			setupContainer( *item, hasEntry );
			return hasEntry;
		}

		// Object: ok if it has at least one importable field.
		if ( p_value.is_object() )
		{
			auto * const item = new QTreeWidgetItem( p_parent, { p_key, "object" } );

			bool hasEntry = false;
			for ( const auto & [ key, value ] : p_value.items() )
			{
				hasEntry = _addNode( item, QString::fromStdString( key ), value, p_pointer / key ) || hasEntry;
			}

			setupContainer( *item, hasEntry );
			return hasEntry;
		}

		const QString content = p_value.is_array() ? QString( "array[%1]" ).arg( p_value.size() )
												   : QString::fromUtf8( p_value.type_name() );
		auto * const  item	  = new QTreeWidgetItem( p_parent, { p_key, content } );
		item->setDisabled( true );
		item->setToolTip( COLUMN_KEY, "Not importable" );
		item->setText( COLUMN_STATUS, "Unsupported" );
		return false;
	}

	bool ImportProperties::_addEntry(
		QTreeWidgetItem * const		 p_parent,
		const QString &				 p_key,
		const Util::Json::Document & p_array,
		Util::Json::FieldPath		 p_fieldPath
	)
	{
		const std::optional<Core::Struct::E_VALUE_TYPE> type = PropertyHelper::detectType( _document, p_fieldPath );

		const QString content
			= QString( "%1[%2]" ).arg( type ? typeName( *type ) : QString( "mixed" ) ).arg( p_array.size() );

		auto * const item = new QTreeWidgetItem( p_parent, { p_key, content } );
		if ( not type )
		{
			item->setDisabled( true );
			item->setToolTip( COLUMN_KEY, "Not importable" );
			item->setText( COLUMN_STATUS, "Unsupported" );
			return false;
		}

		item->setFlags( item->flags() | Qt::ItemIsUserCheckable );
		item->setCheckState( COLUMN_KEY, Qt::Unchecked );

		auto * const cbScope = Helper::makeQObject<QComboBox>( _tree.data() );
		_tree->setItemWidget( item, COLUMN_SCOPE, cbScope );
		connect( cbScope, &QComboBox::currentIndexChanged, this, [ this ]() { _updateStatus(); } );

		auto * const editName = Helper::makeQObject<QLineEdit>( _tree.data() );
		_tree->setItemWidget( item, COLUMN_NAME, editName );
		connect( editName, &QLineEdit::textChanged, this, [ this ]() { _updateStatus(); } );

		_entries.push_back(
			Entry { .item	   = item,
					.fieldPath = std::move( p_fieldPath ),
					.size	   = p_array.size(),
					.type	   = *type,
					.cbScope   = cbScope,
					.editName  = editName }
		);
		return true;
	}

	void ImportProperties::_refresh()
	{
		const QVariant system = _cbSystem->currentData();
		if ( not system.isValid() )
		{
			return;
		}

		const auto & topology	  = App::REG().get<Core::Struct::Topology>( system.value<Entity>() );
		const size_t atomCount	  = topology.getAtomCount();
		const size_t residueCount = topology.getOriginalResidueCount();

		_labelCounts->setText( QString( "%1 atoms, %2 residues" )
								   .arg( Helper::formatNumber( atomCount ) )
								   .arg( Helper::formatNumber( residueCount ) ) );

		for ( Entry & entry : _entries )
		{
			const QSignalBlocker blocker( entry.cbScope );
			entry.cbScope->clear();
			if ( entry.size == atomCount )
			{
				entry.cbScope->addItem( "Atoms", static_cast<int>( Core::Struct::E_SYSTEM_ITEM::ATOM ) );
			}
			if ( entry.size == residueCount )
			{
				entry.cbScope->addItem( "Residues", static_cast<int>( Core::Struct::E_SYSTEM_ITEM::RESIDUE ) );
			}

			const bool enabled = entry.cbScope->count() > 0;
			entry.item->setDisabled( not enabled );
			entry.cbScope->setEnabled( entry.cbScope->count() > 1 );
			entry.editName->setEnabled( enabled );
			entry.item->setToolTip(
				COLUMN_KEY,
				enabled ? QString()
						: QString( "%1 values, the system has %2 atoms and %3 residues" )
							  .arg( Helper::formatNumber( entry.size ) )
							  .arg( Helper::formatNumber( atomCount ) )
							  .arg( Helper::formatNumber( residueCount ) )
			);

			if ( enabled && not entry.enabled )
			{
				entry.item->setCheckState( COLUMN_KEY, Qt::Checked );
				expandAncestors( *entry.item );
			}
			else if ( not enabled )
			{
				entry.item->setData( COLUMN_KEY, Qt::CheckStateRole, QVariant() );
			}

			entry.enabled = enabled;
		}

		int scopeWidth = _tree->header()->sectionSizeHint( COLUMN_SCOPE );
		for ( const Entry & entry : _entries )
		{
			scopeWidth = std::max( scopeWidth, entry.cbScope->sizeHint().width() );
		}
		_tree->header()->resizeSection( COLUMN_SCOPE, scopeWidth );

		_updateImportButton();
		_updateStatus();
	}

	// Enable the import if at least one selected.
	void ImportProperties::_updateImportButton()
	{
		_buttonImport->setEnabled(
			std::ranges::any_of(
				_entries,
				[]( const Entry & p_entry )
				{ return p_entry.enabled && p_entry.item->checkState( COLUMN_KEY ) == Qt::Checked; }
			)
		);
	}

	void ImportProperties::_updateStatus()
	{
		const QVariant system = _cbSystem->currentData();
		if ( not system.isValid() )
		{
			return;
		}

		std::vector<size_t>				   indexes;
		std::vector<Util::Json::FieldPath> paths;
		std::vector<std::string>		   requestedNames;
		for ( size_t i = 0; i < _entries.size(); ++i )
		{
			const Entry & entry = _entries[ i ];
			if ( entry.enabled && entry.item->checkState( COLUMN_KEY ) == Qt::Checked )
			{
				indexes.push_back( i );
				paths.push_back( entry.fieldPath );
				requestedNames.push_back( entry.editName->text().toStdString() );
			}
		}
		const std::vector<std::string> names = PropertyHelper::getNames( paths, requestedNames );

		const QSignalBlocker blocker( _tree );
		for ( const Entry & entry : _entries )
		{
			entry.item->setText( COLUMN_STATUS, entry.enabled ? "Skipped" : "Incompatible" );
			entry.item->setData( COLUMN_STATUS, Qt::ForegroundRole, QVariant() );
		}

		for ( size_t i = 0; i < indexes.size(); ++i )
		{
			const Entry & entry	  = _entries[ indexes[ i ] ];
			const auto	  scope	  = static_cast<Core::Struct::E_SYSTEM_ITEM>( entry.cbScope->currentData().toInt() );
			const bool	  replace = PropertyHelper::hasProperty( system.value<Entity>(), scope, names[ i ] );

			entry.item->setText( COLUMN_STATUS, replace ? "Override" : "New" );
			if ( replace )
			{
				entry.item->setForeground( COLUMN_STATUS, STYLE().getWarningColor() );
			}
		}
	}

	void ImportProperties::_import() const
	{
		std::vector<App::Action::Property::ImportField> fields;
		for ( const Entry & entry : _entries )
		{
			if ( entry.enabled && entry.item->checkState( COLUMN_KEY ) == Qt::Checked )
			{
				fields.push_back(
					App::Action::Property::ImportField {
						.path  = entry.fieldPath,
						.name  = entry.editName->text().toStdString(),
						.scope = static_cast<Core::Struct::E_SYSTEM_ITEM>( entry.cbScope->currentData().toInt() ) }
				);
			}
		}

		App::ACTION().execute<App::Action::Property::Import>(
			_cbSystem->currentData().value<Entity>(), _document, fields
		);
	}
} // namespace VTX::UI::QT::Dialog
