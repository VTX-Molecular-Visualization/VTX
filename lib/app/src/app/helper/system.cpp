#include "app/helper/system.hpp"
#include "app/generic/stale.hpp"
#include "app/helper/trajectory.hpp"
#include "app/system/color.hpp"
#include "app/system/representation.hpp"
#include <algorithm>
#include <cassert>
#include <core/struct/topology.hpp>
#include <stdexcept>
#include <util/exceptions.hpp>
#include <utility>

namespace
{
	VTX::App::System::E_VISIBLE_STATE _getVisibleState(
		const VTX::Util::Math::BitSet &		p_visibility,
		const VTX::Core::Struct::IndexRange p_range
	)
	{
		using namespace VTX::App::System;

		return p_visibility.test( p_range )	 ? E_VISIBLE_STATE::VISIBLE
			   : p_visibility.any( p_range ) ? E_VISIBLE_STATE::PARTIAL
											 : E_VISIBLE_STATE::HIDDEN;
	}

	VTX::App::System::E_SELECTION_STATE _getSelectionState(
		const VTX::Util::Math::BitSet &		p_selection,
		const VTX::Core::Struct::IndexRange p_range
	)
	{
		using namespace VTX::App::System;

		return p_selection.test( p_range )	? E_SELECTION_STATE::FULL
			   : p_selection.any( p_range ) ? E_SELECTION_STATE::PARTIAL
											: E_SELECTION_STATE::NONE;
	}

	VTX::Index _getIndex( const VTX::App::Helper::System::SystemItemView & p_system )
	{
		if ( not p_system.index )
		{
			throw VTX::VTXException( "System item {} requires an index", VTX::toUnderlying( p_system.item ) );
		}
		return *p_system.index;
	}

	VTX::Core::Struct::IndexRangeList _getItemAtoms( const VTX::App::Helper::System::SystemItemView & p_system )
	{
		using namespace VTX::Core::Struct;

		if ( p_system.item == E_SYSTEM_ITEM::SYSTEM )
		{
			return VTX::App::Helper::System::getAtomRangeList( p_system.entity, p_system.item );
		}

		return VTX::App::Helper::System::getAtomRangeList(
			p_system.entity, p_system.item, IndexRangeList( _getIndex( p_system ) )
		);
	}

	VTX::Core::Struct::IndexRangeList _getItemResidues( const VTX::App::Helper::System::SystemItemView & p_system )
	{
		using namespace VTX::Core::Struct;

		if ( p_system.item == E_SYSTEM_ITEM::SYSTEM )
		{
			return VTX::App::Helper::System::getResidueRangeList( p_system.entity, p_system.item );
		}

		return VTX::App::Helper::System::getResidueRangeList(
			p_system.entity, p_system.item, IndexRangeList( _getIndex( p_system ) )
		);
	}

	bool _isAtomRangesRoot(
		const VTX::Core::Struct::Topology &				 p_topology,
		const VTX::App::Helper::System::SystemItemView & p_system,
		const VTX::Core::Struct::IndexRangeList &		 p_ranges
	)
	{
		using namespace VTX::Core::Struct;

		// Check if indexes contained but not parent.
		switch ( p_system.item )
		{
		case E_SYSTEM_ITEM::SYSTEM: return p_ranges.count() == p_topology.getAtomCount();
		case E_SYSTEM_ITEM::CATEGORY:
			return p_ranges.contains( p_topology.getCategoryAtomRangeList( _getIndex( p_system ) ) )
				   && not p_ranges.contains( p_topology.getAtomRange() );
		case E_SYSTEM_ITEM::CHAIN:
			return p_ranges.contains( p_topology.getChainAtomRange( _getIndex( p_system ) ) )
				   && not p_ranges.contains( p_topology.getAtomRange() );
		case E_SYSTEM_ITEM::RESIDUE:
		{
			const IndexRange chainRange
				= p_topology.getChainAtomRange( p_topology.getResidueChainIndex( _getIndex( p_system ) ) );
			return p_ranges.contains( p_topology.getResidueAtomRange( _getIndex( p_system ) ) )
				   && not p_ranges.contains( chainRange );
		}
		case E_SYSTEM_ITEM::ATOM:
		{
			const IndexRange residueRange
				= p_topology.getResidueAtomRange( p_topology.getAtomResidueIndex( _getIndex( p_system ) ) );
			return p_ranges.contains( _getIndex( p_system ) ) && not p_ranges.contains( residueRange );
		}
		default: return false;
		}
	}
} // namespace

namespace VTX::App::Helper::System
{
	Core::Struct::IndexRangeList getAtomRangeList(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const Core::Struct::IndexRangeList & p_ranges
	)
	{
		using namespace Core::Struct;

		const auto &   topology = REG().get<Core::Struct::Topology>( p_ent );
		IndexRangeList atoms;

		switch ( p_item )
		{
		case E_SYSTEM_ITEM::SYSTEM: return IndexRangeList( topology.getAtomRange() );
		case E_SYSTEM_ITEM::CATEGORY:
			for ( const auto & index : p_ranges )
			{
				atoms.mergeInPlace( topology.getCategoryAtomRangeList( index ) );
			}
			break;
		case E_SYSTEM_ITEM::CHAIN:
			for ( const auto & index : p_ranges )
			{
				atoms.addRange( topology.getChainAtomRange( index ) );
			}
			break;
		case E_SYSTEM_ITEM::RESIDUE:
			for ( const auto & index : p_ranges )
			{
				atoms.addRange( topology.getResidueAtomRange( index ) );
			}
			break;
		case E_SYSTEM_ITEM::ATOM: return p_ranges;
		default: assert( false && "Unhandled E_SYSTEM_ITEM type in getAtomRangeList()." ); break;
		}

		return atoms;
	}

	Core::Struct::IndexRangeList getResidueRangeList(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const Core::Struct::IndexRangeList & p_ranges
	)
	{
		using namespace Core::Struct;

		const auto &   topology = REG().get<Core::Struct::Topology>( p_ent );
		IndexRangeList residues;

		switch ( p_item )
		{
		case E_SYSTEM_ITEM::SYSTEM:
			return IndexRangeList( IndexRange::fromFirstCount( 0, topology.getResidueCount() ) );
		case E_SYSTEM_ITEM::CATEGORY:
			for ( const auto & index : p_ranges )
			{
				for ( const Index residue :
					  topology.getCategoryResidues( static_cast<Core::ChemDB::Category::TYPE>( index ) ) )
				{
					residues.addRange( IndexRange( residue ) );
				}
			}
			break;
		case E_SYSTEM_ITEM::CHAIN:
			for ( const auto & index : p_ranges )
			{
				residues.addRange( topology.getChainResidueRange( index ) );
			}
			break;
		case E_SYSTEM_ITEM::RESIDUE: return p_ranges;
		case E_SYSTEM_ITEM::ATOM:
			for ( const auto & index : p_ranges )
			{
				residues.addRange( IndexRange( topology.getAtomResidueIndex( index ) ) );
			}
			break;
		default: assert( false && "Unhandled E_SYSTEM_ITEM type in getResidueRangeList()." ); break;
		}

		return residues;
	}

	Vec3f getAtomPosition( const Entity p_entity, const Index p_atom )
	{
		Vec3f	   position;
		const bool available = App::Helper::Trajectory::visitCurrentFrame(
			p_entity,
			[ & ]( const Core::Struct::FrameView p_positions )
			{
				if ( p_atom >= p_positions.size() )
				{
					throw std::out_of_range( "Atom position is unavailable." );
				}
				position = p_positions[ p_atom ];
			}
		);
		if ( not available )
		{
			throw std::out_of_range( "Atom position is unavailable." );
		}

		return position;
	}

	const Util::Math::Grid<Index> & getAtomGrid( const Entity p_entity )
	{
		Registry & registry = REG();
		if ( registry.all_of<Generic::StaleAtomGrid>( p_entity ) )
		{
			Util::Math::Grid<Index> atomGrid;
			if ( not App::Helper::Trajectory::visitCurrentFrame(
					 p_entity,
					 [ &atomGrid ]( const Core::Struct::FrameView p_positions )
					 {
						 for ( Index atom = 0; atom < static_cast<Index>( p_positions.size() ); ++atom )
						 {
							 atomGrid.add( atom, p_positions[ atom ] );
						 }
					 }
				 ) )
			{
				throw std::out_of_range( "Trajectory frame is unavailable." );
			}
			registry.replace<Util::Math::Grid<Index>>( p_entity, std::move( atomGrid ) );
			registry.remove<Generic::StaleAtomGrid>( p_entity );
		}

		return registry.get<Util::Math::Grid<Index>>( p_entity );
	}

	void invalidateAtomGrid( const Entity p_entity ) { REG().emplace_or_replace<Generic::StaleAtomGrid>( p_entity ); }

	App::System::E_VISIBLE_STATE getVisibleState( const SystemItemView & p_system )
	{
		using namespace Core::Struct;
		using namespace App::System;

		const Entity ent		= p_system.entity;
		const auto & reg		= REG();
		const auto & topology	= reg.get<Core::Struct::Topology>( ent );
		const auto & visibility = reg.get<App::System::Visibility>( ent );

		switch ( p_system.item )
		{
		case E_SYSTEM_ITEM::SYSTEM: return _getVisibleState( visibility.atoms, topology.getAtomRange() );
		case E_SYSTEM_ITEM::CATEGORY:
		{
			const IndexRangeList atoms = topology.getCategoryAtomRangeList( _getIndex( p_system ) );
			if ( atoms.isEmpty() )
			{
				return E_VISIBLE_STATE::HIDDEN;
			}
			return visibility.atoms.test( atoms )  ? E_VISIBLE_STATE::VISIBLE
				   : visibility.atoms.any( atoms ) ? E_VISIBLE_STATE::PARTIAL
												   : E_VISIBLE_STATE::HIDDEN;
		}
		case E_SYSTEM_ITEM::CHAIN:
			return _getVisibleState( visibility.atoms, topology.getChainAtomRange( _getIndex( p_system ) ) );
		case E_SYSTEM_ITEM::RESIDUE:
			return _getVisibleState( visibility.atoms, topology.getResidueAtomRange( _getIndex( p_system ) ) );
		case E_SYSTEM_ITEM::ATOM:
			return visibility.atoms.test( _getIndex( p_system ) ) ? E_VISIBLE_STATE::VISIBLE : E_VISIBLE_STATE::HIDDEN;
		default: break;
		}

		return E_VISIBLE_STATE::HIDDEN;
	}

	App::System::E_SELECTION_STATE getSelectionState( const SystemItemView & p_system )
	{
		using namespace Core::Struct;
		using namespace App::System;

		const Entity ent	   = p_system.entity;
		const auto & reg	   = REG();
		const auto & topology  = reg.get<Core::Struct::Topology>( ent );
		const auto & selection = reg.get<App::System::Selection>( ent );

		switch ( p_system.item )
		{
		case E_SYSTEM_ITEM::SYSTEM: return _getSelectionState( selection.atoms, topology.getAtomRange() );
		case E_SYSTEM_ITEM::CATEGORY:
		{
			const IndexRangeList atoms = topology.getCategoryAtomRangeList( _getIndex( p_system ) );
			if ( atoms.isEmpty() )
			{
				return E_SELECTION_STATE::NONE;
			}
			return selection.atoms.test( atoms )  ? E_SELECTION_STATE::FULL
				   : selection.atoms.any( atoms ) ? E_SELECTION_STATE::PARTIAL
												  : E_SELECTION_STATE::NONE;
		}
		case E_SYSTEM_ITEM::CHAIN:
			return _getSelectionState( selection.atoms, topology.getChainAtomRange( _getIndex( p_system ) ) );
		case E_SYSTEM_ITEM::RESIDUE:
			return _getSelectionState( selection.atoms, topology.getResidueAtomRange( _getIndex( p_system ) ) );
		case E_SYSTEM_ITEM::ATOM:
			return selection.atoms.test( _getIndex( p_system ) ) ? E_SELECTION_STATE::FULL : E_SELECTION_STATE::NONE;
		default: break;
		}

		return E_SELECTION_STATE::NONE;
	}

	std::optional<Renderer::E_COLOR_SCHEME> getColorScheme( const SystemItemView & p_system )
	{
		const auto &					   color = REG().get<App::System::Color>( p_system.entity );
		const Core::Struct::IndexRangeList atoms = _getItemAtoms( p_system );

		for ( const auto & [ scheme, rangeList ] : color.colorSchemeAtoms )
		{
			if ( rangeList.contains( atoms ) )
			{
				return scheme;
			}
		}
		for ( const auto & [ _, rangeList ] : color.customColorAtoms )
		{
			if ( rangeList.contains( atoms ) )
			{
				return Renderer::E_COLOR_SCHEME::CUSTOM;
			}
		}
		for ( const auto & [ _, rangeList ] : color.carbonCustomColorAtoms )
		{
			if ( rangeList.contains( atoms ) )
			{
				return Renderer::E_COLOR_SCHEME::CARBON_CUSTOM;
			}
		}
		for ( const auto & [ _, rangeList ] : color.propertyColorAtoms )
		{
			if ( rangeList.contains( atoms ) )
			{
				return Renderer::E_COLOR_SCHEME::PROPERTY;
			}
		}

		return std::nullopt;
	}

	std::optional<Renderer::Color::PropertyColor> getPropertyColor( const SystemItemView & p_system )
	{
		const auto &					   color = REG().get<App::System::Color>( p_system.entity );
		const Core::Struct::IndexRangeList atoms = _getItemAtoms( p_system );

		for ( const auto & [ propertyColor, rangeList ] : color.propertyColorAtoms )
		{
			if ( rangeList.contains( atoms ) )
			{
				return propertyColor;
			}
		}

		return std::nullopt;
	}

	std::optional<Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE> getSecondaryStructureColorScheme(
		const SystemItemView & p_system
	)
	{
		using namespace Core::Struct;

		const auto &		 color	  = REG().get<App::System::Color>( p_system.entity );
		const IndexRangeList residues = _getItemResidues( p_system );

		for ( const auto & [ scheme, rangeList ] : color.colorSchemeSecondaryStructureResidues )
		{
			if ( rangeList.contains( residues ) )
			{
				return scheme;
			}
		}
		for ( const auto & [ _, rangeList ] : color.customSecondaryStructureColorResidues )
		{
			if ( rangeList.contains( residues ) )
			{
				return Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE::CUSTOM;
			}
		}

		return std::nullopt;
	}

	size_t countAssignedColorAtoms( const App::System::Color & p_color )
	{
		size_t count = 0;
		forEachAtomRangeList(
			p_color, [ &count ]( const Core::Struct::IndexRangeList & p_rangeList ) { count += p_rangeList.count(); }
		);
		return count;
	}

	size_t countAssignedSecondaryStructureResidues( const App::System::Color & p_color )
	{
		size_t count = 0;

		for ( const auto & [ _, rangeList ] : p_color.colorSchemeSecondaryStructureResidues )
		{
			count += rangeList.count();
		}
		for ( const auto & [ _, rangeList ] : p_color.customSecondaryStructureColorResidues )
		{
			count += rangeList.count();
		}

		return count;
	}

	bool isColorSchemeRoot( const SystemItemView & p_system )
	{
		using namespace Core::Struct;
		using namespace App::System;

		const Entity ent	  = p_system.entity;
		const auto & reg	  = REG();
		const auto & topology = reg.get<Core::Struct::Topology>( ent );
		const auto & color	  = reg.get<Color>( ent );

		bool isRoot = false;
		forEachAtomRangeList(
			color,
			[ & ]( const Core::Struct::IndexRangeList & p_ranges )
			{ isRoot = isRoot || _isAtomRangesRoot( topology, p_system, p_ranges ); }
		);
		if ( isRoot )
		{
			return true;
		}

		auto isRootForResidueRanges = [ & ]( const Core::Struct::IndexRangeList & ranges )
		{
			switch ( p_system.item )
			{
			case E_SYSTEM_ITEM::SYSTEM:
				if ( ranges.count() == topology.getResidueCount() )
				{
					return true;
				}
				break;
			case E_SYSTEM_ITEM::CATEGORY:
			{
				Core::Struct::IndexRangeList categoryResidues;
				for ( const Index residue : topology.getCategoryResidues(
						  static_cast<Core::ChemDB::Category::TYPE>( _getIndex( p_system ) )
					  ) )
				{
					categoryResidues.addRange( Core::Struct::IndexRange( residue ) );
				}
				const Core::Struct::IndexRange systemRange
					= Core::Struct::IndexRange::fromFirstCount( 0, topology.getResidueCount() );
				if ( ranges.contains( categoryResidues ) && not ranges.contains( systemRange ) )
				{
					return true;
				}
			}
			break;
			case E_SYSTEM_ITEM::CHAIN:
			{
				const Core::Struct::IndexRange systemRange
					= Core::Struct::IndexRange::fromFirstCount( 0, topology.getResidueCount() );
				if ( ranges.contains( topology.getChainResidueRange( _getIndex( p_system ) ) )
					 && not ranges.contains( systemRange ) )
				{
					return true;
				}
			}
			break;
			case E_SYSTEM_ITEM::RESIDUE:
			{
				const Core::Struct::IndexRange chainRange
					= topology.getChainResidueRange( topology.getResidueChainIndex( _getIndex( p_system ) ) );
				if ( ranges.contains( _getIndex( p_system ) ) && not ranges.contains( chainRange ) )
				{
					return true;
				}
			}
			break;
			case E_SYSTEM_ITEM::ATOM:
			{
				const Index					   residueIndex = topology.getAtomResidueIndex( _getIndex( p_system ) );
				const Core::Struct::IndexRange chainRange
					= topology.getChainResidueRange( topology.getResidueChainIndex( residueIndex ) );
				if ( ranges.contains( residueIndex ) && not ranges.contains( chainRange ) )
				{
					return true;
				}
				break;
			}
			default: break;
			}

			return false;
		};

		for ( const auto & [ _, ranges ] : color.colorSchemeSecondaryStructureResidues )
		{
			if ( isRootForResidueRanges( ranges ) )
			{
				return true;
			}
		}
		return std::ranges::any_of(
			color.customSecondaryStructureColorResidues,
			[ &isRootForResidueRanges ]( const auto & entry ) { return isRootForResidueRanges( entry.second ); }
		);
	}

	std::optional<Entity> getRepresentation( const SystemItemView & p_system )
	{
		using namespace Core::Struct;

		const auto &		 representation = REG().get<App::System::Representation>( p_system.entity );
		const IndexRangeList atoms			= _getItemAtoms( p_system );

		for ( const auto & [ scheme, rangeList ] : representation.presetAtoms )
		{
			if ( rangeList.contains( atoms ) )
			{
				return scheme;
			}
		}

		return std::nullopt;
	}

	bool isRepresentationRoot( const SystemItemView & p_system )
	{
		using namespace Core::Struct;
		using namespace App::System;

		const Entity ent			= p_system.entity;
		const auto & reg			= REG();
		const auto & topology		= reg.get<Core::Struct::Topology>( ent );
		const auto & representation = reg.get<Representation>( ent );

		return std::ranges::any_of(
			representation.presetAtoms,
			[ & ]( const auto & p_entry ) { return _isAtomRangesRoot( topology, p_system, p_entry.second ); }
		);
	}

} // namespace VTX::App::Helper::System
