#include "ui/qt/model/system_model.hpp"
#include "ui/qt/helper.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/settings.hpp"
#include "ui/qt/style/icons.hpp"
#include "ui/qt/style/style_manager.hpp"
#include <algorithm>
#include <app/helper/scene.hpp>
#include <app/helper/system.hpp>
#include <core/struct/molecule.hpp>
#include <io/reader.hpp>
#include <iterator>
#include <string_view>
#include <utility>

namespace VTX::UI::QT::Model
{
	SystemModel::SystemModel( const Entity p_system, QObject * p_parent ) :
		QAbstractItemModel( p_parent ), _system( p_system )
	{
		_viewMode = static_cast<ViewMode>(
			SETTINGS().value( SETTING_KEY_TREE_VIEW_MODE, VTX::toUnderlying( ViewMode::ByChain ) ).toInt()
		);

		if ( _viewMode == ViewMode::ByMolecule )
		{
			_buildMoleculeTree();
		}
	}

	int SystemModel::columnCount( const QModelIndex & p_parent ) const { return 1; }

	int SystemModel::rowCount( const QModelIndex & p_parent ) const
	{
		using namespace Core::Struct;

		const auto & data = App::REG().get<Core::Struct::Topology>( _system );

		// Top level.
		if ( not p_parent.isValid() )
		{
			return 1;
		}

		E_SYSTEM_ITEM item {};
		Index		  index {};
		unpack( p_parent.internalId(), item, index );

		switch ( item )
		{
		case E_SYSTEM_ITEM::SYSTEM:
		{
			if ( _viewMode == ViewMode::ByCategory )
			{
				int count = 0;
				for ( const auto & residues : data.categoryResidues )
				{
					if ( not residues.empty() )
					{
						++count;
					}
				}
				return count;
			}

			if ( _viewMode == ViewMode::ByMolecule )
			{
				return static_cast<int>( _moleculeTree->systemRows.size() );
			}

			return data.getChainCount();
		}
		case E_SYSTEM_ITEM::MOLECULE:
		{
			if ( index >= _moleculeTree->moleculeResidues.size() )
			{
				return 0;
			}

			return static_cast<int>( _moleculeTree->moleculeResidues[ index ].size() );
		}
		case E_SYSTEM_ITEM::CATEGORY:
		{
			if ( index >= data.categoryResidues.size() )
			{
				return 0;
			}

			return static_cast<int>( data.categoryResidues[ index ].size() );
		}
		case E_SYSTEM_ITEM::CHAIN:
		{
			if ( index >= data.getChainCount() )
			{
				return 0;
			}

			return data.chainResidueCounts[ index ];
		}
		case E_SYSTEM_ITEM::RESIDUE:
		{
			if ( index >= data.getResidueCount() )
			{
				return 0;
			}

			return data.residueAtomCounts[ index ];
		}
		default: return 0;
		}
	}

	QVariant SystemModel::data( const QModelIndex & p_index, int p_role ) const
	{
		using namespace Core::Struct;
		using namespace Style;

		if ( not p_index.isValid() )
		{
			return {};
		}

		E_SYSTEM_ITEM item {};
		Index		  index {};
		unpack( p_index.internalId(), item, index );

		const auto & data = App::REG().get<Core::Struct::Topology>( _system );

		switch ( p_role )
		{
		case Qt::DisplayRole:
			switch ( item )
			{
			case E_SYSTEM_ITEM::SYSTEM:
			{
				return QString::fromStdString(
					App::Helper::Scene::getSystemName( App::REG().get<IO::Metadata>( _system ) )
				);
			}
			case E_SYSTEM_ITEM::CHAIN:
			{
				assert( index < data.getChainCount() );

				if ( not data.chainNames[ index ].empty() )
				{
					return QString::fromStdString( data.chainNames[ index ] );
				}
				else
				{
					return "-";
				}
			}
			case E_SYSTEM_ITEM::CATEGORY:
			{
				assert( index < Core::ChemDB::Category::TYPE_STR.size() );
				const std::string_view name = Core::ChemDB::Category::TYPE_STR[ index ];
				return QString::fromUtf8( name.data(), static_cast<int>( name.size() ) );
			}
			case E_SYSTEM_ITEM::MOLECULE:
			{
				if ( std::cmp_greater_equal( index, _moleculeTree->moleculeLabels.size() ) )
				{
					return {};
				}

				return _moleculeTree->moleculeLabels[ index ];
			}
			case E_SYSTEM_ITEM::RESIDUE:
			{
				assert( index < data.getResidueCount() );

				// Residue without molecule, displayed under the system: label it as a (single residue) molecule.
				if ( _viewMode == ViewMode::ByMolecule && index < _moleculeTree->residueMolecule.size()
					 && _moleculeTree->residueMolecule[ index ] == MoleculeTree::NO_MOLECULE )
				{
					return Helper::moleculeLabel( data, IndexRangeList( data.getResidueAtomRange( index ) ) );
				}

				const std::string & residueName = data.getResidueName( index );
				if ( not residueName.empty() )
				{
					return QString::fromStdString( residueName );
				}
				else
				{
					return "-";
				}
			}
			case E_SYSTEM_ITEM::ATOM:
			{
				assert( index < data.getAtomCount() );

				const std::string & atomName = data.getAtomName( index );
				if ( not atomName.empty() )
				{
					return QString::fromStdString( atomName );
				}
				else
				{
					return "-";
				}
			}
			default:
			{
				return {};
			}
			}

		case Roles::ItemRole: return toUnderlying( item );
		case Roles::SelectionStateRole:
			return toUnderlying( App::Helper::System::getSelectionState( { _system, item, index } ) );
		case Qt::DecorationRole:
			switch ( item )
			{
			case E_SYSTEM_ITEM::SYSTEM:
			{
				return STYLE().iconFromCodepoint( Icons::SYSTEM );
			}
			case E_SYSTEM_ITEM::CHAIN:
			{
				return STYLE().iconFromCodepoint( Icons::CHAIN );
			}
			case E_SYSTEM_ITEM::CATEGORY:
			{
				return STYLE().iconFromCodepoint( Icons::CATEGORY );
			}
			case E_SYSTEM_ITEM::MOLECULE:
			{
				return STYLE().iconFromCodepoint( Icons::MOLECULE );
			}
			case E_SYSTEM_ITEM::RESIDUE:
			{
				return STYLE().iconFromCodepoint( Icons::RESIDUE );
			}
			default:
			{
				return {};
			}
			}
		case Roles::VisibleRole:
			return toUnderlying( App::Helper::System::getVisibleState( { _system, item, index } ) );
		case Roles::ColorSchemeRootRole: return App::Helper::System::isColorSchemeRoot( { _system, item, index } );
		case Roles::RepresentationRootRole:
			return App::Helper::System::isRepresentationRoot( { _system, item, index } );
		default: return {};
		}
	}

	QModelIndex SystemModel::index( int p_row, int p_column, const QModelIndex & p_parent ) const
	{
		using namespace Core::Struct;

		if ( p_column != 0 || p_row < 0 )
		{
			return {};
		}

		const auto & data = App::REG().get<Core::Struct::Topology>( _system );

		// System.
		if ( not p_parent.isValid() )
		{
			if ( p_row != 0 )
			{
				return {};
			}

			return createIndex( p_row, p_column, pack( E_SYSTEM_ITEM::SYSTEM, 0 ) );
		}

		E_SYSTEM_ITEM item {};
		Index		  index {};
		unpack( p_parent.internalId(), item, index );

		switch ( item )
		{
		// Chain.
		case E_SYSTEM_ITEM::SYSTEM:
		{
			if ( _viewMode == ViewMode::ByCategory )
			{
				const Index category = _categoryFromRow( p_row );
				if ( category >= toUnderlying( Core::ChemDB::Category::TYPE::COUNT ) )
				{
					return {};
				}

				return createIndex( p_row, p_column, pack( E_SYSTEM_ITEM::CATEGORY, category ) );
			}

			if ( _viewMode == ViewMode::ByMolecule )
			{
				if ( std::cmp_greater_equal( p_row, _moleculeTree->systemRows.size() ) )
				{
					return {};
				}

				const auto & [ rowItem, rowIndex ] = _moleculeTree->systemRows[ p_row ];
				return createIndex( p_row, p_column, pack( rowItem, rowIndex ) );
			}

			if ( std::cmp_greater_equal( p_row, data.getChainCount() ) )
			{
				return {};
			}

			return createIndex( p_row, p_column, pack( E_SYSTEM_ITEM::CHAIN, p_row ) );
		}
		case E_SYSTEM_ITEM::CATEGORY:
		{
			if ( index >= data.categoryResidues.size()
				 || std::cmp_greater_equal( p_row, data.categoryResidues[ index ].size() ) )
			{
				return {};
			}

			return createIndex(
				p_row, p_column, pack( E_SYSTEM_ITEM::RESIDUE, data.categoryResidues[ index ][ p_row ] )
			);
		}
		case E_SYSTEM_ITEM::MOLECULE:
		{
			if ( index >= _moleculeTree->moleculeResidues.size()
				 || std::cmp_greater_equal( p_row, _moleculeTree->moleculeResidues[ index ].size() ) )
			{
				return {};
			}

			return createIndex(
				p_row, p_column, pack( E_SYSTEM_ITEM::RESIDUE, _moleculeTree->moleculeResidues[ index ][ p_row ] )
			);
		}
		// Residue.
		case E_SYSTEM_ITEM::CHAIN:
		{
			if ( index >= data.getChainCount() || std::cmp_greater_equal( p_row, data.chainResidueCounts[ index ] ) )
			{
				return {};
			}

			return createIndex(
				p_row, p_column, pack( E_SYSTEM_ITEM::RESIDUE, data.chainFirstResidues[ index ] + p_row )
			);
		}
		// Atom.
		case E_SYSTEM_ITEM::RESIDUE:
		{
			if ( index >= data.getResidueCount() || std::cmp_greater_equal( p_row, data.residueAtomCounts[ index ] ) )
			{
				return {};
			}

			return createIndex(
				p_row, p_column, pack( E_SYSTEM_ITEM::ATOM, data.residueFirstAtomIndexes[ index ] + p_row )
			);
		}
		default: return {};
		}
	}

	QModelIndex SystemModel::parent( const QModelIndex & p_index ) const
	{
		using namespace Core::Struct;

		if ( not p_index.isValid() )
		{
			return {};
		}

		E_SYSTEM_ITEM item {};
		Index		  index {};
		unpack( p_index.internalId(), item, index );

		const auto & data = App::REG().get<Core::Struct::Topology>( _system );

		// Root.
		if ( item == E_SYSTEM_ITEM::SYSTEM )
		{
			return {};
		}

		switch ( item )
		{
		case E_SYSTEM_ITEM::CATEGORY:
		{
			if ( index >= data.categoryResidues.size() )
			{
				return {};
			}

			return createIndex( 0, 0, pack( E_SYSTEM_ITEM::SYSTEM, 0 ) );
		}
		case E_SYSTEM_ITEM::CHAIN:
		{
			if ( index >= data.getChainCount() )
			{
				return {};
			}

			return createIndex( 0, 0, pack( E_SYSTEM_ITEM::SYSTEM, 0 ) );
		}
		case E_SYSTEM_ITEM::MOLECULE:
		{
			if ( index >= _moleculeTree->moleculeRow.size() )
			{
				return {};
			}

			return createIndex( 0, 0, pack( E_SYSTEM_ITEM::SYSTEM, 0 ) );
		}
		case E_SYSTEM_ITEM::RESIDUE:
		{
			if ( index >= data.getResidueCount() )
			{
				return {};
			}

			if ( _viewMode == ViewMode::ByCategory )
			{
				const Index category = static_cast<Index>( toUnderlying( data.getResidueCategory( index ) ) );
				const int	row		 = _categoryRow( category );
				if ( row < 0 )
				{
					return {};
				}

				return createIndex( row, 0, pack( E_SYSTEM_ITEM::CATEGORY, category ) );
			}

			if ( _viewMode == ViewMode::ByMolecule )
			{
				if ( index >= _moleculeTree->residueMolecule.size() )
				{
					return {};
				}

				const Index molecule = _moleculeTree->residueMolecule[ index ];
				if ( molecule == MoleculeTree::NO_MOLECULE )
				{
					return createIndex( 0, 0, pack( E_SYSTEM_ITEM::SYSTEM, 0 ) );
				}

				return createIndex(
					_moleculeTree->moleculeRow[ molecule ], 0, pack( E_SYSTEM_ITEM::MOLECULE, molecule )
				);
			}

			const Index chain		= data.residueChainIndexes[ index ];
			const int	rowInSystem = static_cast<int>( chain );
			return createIndex( rowInSystem, 0, pack( E_SYSTEM_ITEM::CHAIN, chain ) );
		}
		case E_SYSTEM_ITEM::ATOM:
		{
			if ( index >= data.getAtomCount() )
			{
				return {};
			}

			const Index residue = data.atomResidueIndexes[ index ];
			if ( _viewMode == ViewMode::ByCategory )
			{
				const Index category = static_cast<Index>( toUnderlying( data.getResidueCategory( residue ) ) );
				if ( category >= data.categoryResidues.size() )
				{
					return {};
				}

				const auto & residues = data.categoryResidues[ category ];
				const auto	 it		  = std::ranges::find( residues, residue );
				if ( it == residues.end() )
				{
					return {};
				}

				return createIndex(
					static_cast<int>( std::distance( residues.begin(), it ) ),
					0,
					pack( E_SYSTEM_ITEM::RESIDUE, residue )
				);
			}

			if ( _viewMode == ViewMode::ByMolecule )
			{
				if ( residue >= _moleculeTree->residueRow.size() )
				{
					return {};
				}

				return createIndex( _moleculeTree->residueRow[ residue ], 0, pack( E_SYSTEM_ITEM::RESIDUE, residue ) );
			}

			const Index chain	   = data.residueChainIndexes[ residue ];
			const int	rowInChain = static_cast<int>( residue - data.chainFirstResidues[ chain ] );
			return createIndex( rowInChain, 0, pack( E_SYSTEM_ITEM::RESIDUE, residue ) );
		}
		default: return {};
		}
	}

	void SystemModel::setViewMode( const ViewMode p_mode )
	{
		if ( _viewMode == p_mode )
		{
			return;
		}

		beginResetModel();
		_viewMode = p_mode;
		if ( _viewMode == ViewMode::ByMolecule )
		{
			_buildMoleculeTree();
		}
		endResetModel();
	}

	void SystemModel::_buildMoleculeTree()
	{
		using namespace Core::Struct;

		if ( _moleculeTree.has_value() )
		{
			return;
		}

		MoleculeTree tree;
		const auto & topology	  = App::REG().get<Topology>( _system );
		const auto * molecules	  = App::REG().try_get<Molecules>( _system );
		const bool	 useMolecules = molecules != nullptr && not molecules->noBonds;
		const Index	 residueCount = static_cast<Index>( topology.getResidueCount() );

		tree.residueMolecule.assign( residueCount, MoleculeTree::NO_MOLECULE );
		tree.residueRow.assign( residueCount, -1 );

		// Top level rows, sorted afterwards by first atom: { first atom, item, index }.
		struct SystemRow
		{
			Index		  firstAtom;
			E_SYSTEM_ITEM item;
			Index		  index;
		};

		std::vector<SystemRow> systemRows;

		// Residue -> molecule: a residue belongs to the molecule containing its first atom.
		if ( useMolecules )
		{
			const size_t moleculeCount = molecules->molecules.size();
			tree.moleculeResidues.resize( moleculeCount );
			tree.moleculeRow.resize( moleculeCount, -1 );
			tree.moleculeLabels.reserve( static_cast<qsizetype>( moleculeCount ) );

			Index molecule = 0;
			for ( const IndexRangeList & it_molecule : molecules->molecules )
			{
				if ( it_molecule.isEmpty() )
				{
					tree.moleculeLabels.append( QString() );
					++molecule;
					continue;
				}

				for ( auto it = it_molecule.rangeBegin(); it != it_molecule.rangeEnd(); ++it )
				{
					const Index lastResidue = topology.getAtomResidueIndex( it->last - 1 );
					for ( Index residue = topology.getAtomResidueIndex( it->first ); residue <= lastResidue; ++residue )
					{
						const Index firstAtom = topology.getResidueAtomRange( residue ).first;
						if ( firstAtom >= it->first && firstAtom < it->last )
						{
							tree.residueMolecule[ residue ] = molecule;
						}
					}
				}

				tree.moleculeLabels.append( Helper::moleculeLabel( topology, it_molecule ) );
				systemRows.push_back( { it_molecule.getFirst(), E_SYSTEM_ITEM::MOLECULE, molecule } );
				++molecule;
			}
		}

		// Molecule -> residues (ascending), and residues without molecule as system rows.
		for ( Index residue = 0; residue < residueCount; ++residue )
		{
			const Index molecule = tree.residueMolecule[ residue ];
			if ( molecule == MoleculeTree::NO_MOLECULE )
			{
				systemRows.push_back(
					{ topology.getResidueAtomRange( residue ).first, E_SYSTEM_ITEM::RESIDUE, residue }
				);
				continue;
			}

			tree.residueRow[ residue ] = static_cast<int>( tree.moleculeResidues[ molecule ].size() );
			tree.moleculeResidues[ molecule ].push_back( residue );
		}

		// If there is no molecules, we sort the list by atom ID. Else, the molecule list order is used.
		if ( molecules->noBonds )
		{
			std::ranges::stable_sort( systemRows, {}, &SystemRow::firstAtom );
		}

		tree.systemRows.reserve( systemRows.size() );
		for ( const SystemRow & it_row : systemRows )
		{
			const int rowIndex = static_cast<int>( tree.systemRows.size() );
			if ( it_row.item == E_SYSTEM_ITEM::MOLECULE )
			{
				tree.moleculeRow[ it_row.index ] = rowIndex;
			}
			else
			{
				tree.residueRow[ it_row.index ] = rowIndex;
			}
			tree.systemRows.emplace_back( it_row.item, it_row.index );
		}

		_moleculeTree = std::move( tree );
	}

	Index SystemModel::_categoryFromRow( const int p_row ) const
	{
		const auto & data = App::REG().get<Core::Struct::Topology>( _system );

		int row = 0;
		for ( Index category = 0; category < data.categoryResidues.size(); ++category )
		{
			if ( data.categoryResidues[ category ].empty() )
			{
				continue;
			}

			if ( row == p_row )
			{
				return category;
			}

			++row;
		}

		return static_cast<Index>( data.categoryResidues.size() );
	}

	int SystemModel::_categoryRow( const Index p_category ) const
	{
		const auto & data = App::REG().get<Core::Struct::Topology>( _system );
		if ( p_category >= data.categoryResidues.size() || data.categoryResidues[ p_category ].empty() )
		{
			return -1;
		}

		int row = 0;
		for ( Index category = 0; category < p_category; ++category )
		{
			if ( not data.categoryResidues[ category ].empty() )
			{
				++row;
			}
		}

		return row;
	}

	QModelIndex SystemModel::makeIndex(
		const int						  p_row,
		const Core::Struct::E_SYSTEM_ITEM p_type,
		const Index						  p_index
	) const
	{
		const quintptr id = pack( p_type, p_index );
		return createIndex( p_row, 0, id );
	}

	quintptr SystemModel::pack( const Core::Struct::E_SYSTEM_ITEM p_item, const Index p_index )
	{
		static_assert( sizeof( quintptr ) >= 8, "pack/unpack requires 64-bit (quintptr >= 8 bytes)" );

		// [ p_item:8 |  p_index:32 ]  <= 40 bits
		return ( static_cast<quintptr>( p_item ) << 32 ) | // bits 32..39
			   ( static_cast<quintptr>( p_index ) );	   // bits  0..31
	}

	void SystemModel::unpack( const quintptr p_v, Core::Struct::E_SYSTEM_ITEM & p_item, Index & p_index )
	{
		p_item	= Core::Struct::E_SYSTEM_ITEM( ( p_v >> 32 ) & 0xFFu ); // 8 bits
		p_index = static_cast<Index>( p_v & 0xFFFFFFFFu );				// 32 bits
	}
} // namespace VTX::UI::QT::Model
