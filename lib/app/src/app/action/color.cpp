#include "app/action/color.hpp"
#include "app/helper/property.hpp"
#include "app/helper/system.hpp"
#include "app/system/selection.hpp"
#include <cassert>
#include <map>
#include <optional>

namespace VTX::App::Action::Color
{
	namespace
	{
		void _removeAtoms( App::System::Color & p_color, const Core::Struct::IndexRangeList & p_atoms )
		{
			for ( auto & [ _, rangeList ] : p_color.colorSchemeAtoms )
			{
				rangeList.substractInPlace( p_atoms );
			}
			for ( auto & [ _, rangeList ] : p_color.customColorAtoms )
			{
				rangeList.substractInPlace( p_atoms );
			}
			for ( auto & [ _, rangeList ] : p_color.carbonCustomColorAtoms )
			{
				rangeList.substractInPlace( p_atoms );
			}
			for ( auto & [ _, rangeList ] : p_color.propertyColorAtoms )
			{
				rangeList.substractInPlace( p_atoms );
			}
			std::erase_if( p_color.propertyColorAtoms, []( const auto & p_entry ) { return p_entry.second.isEmpty(); } );
		}

		template<Core::Struct::E_SYSTEM_ITEM ITEM>
		void _add(
			const Entity							  p_ent,
			const Renderer::E_COLOR_SCHEME			  p_scheme,
			const Core::Struct::IndexRangeList &	  p_ranges,
			const std::optional<Renderer::ColorIndex> p_colorIndex
		)
		{
			auto &						  reg	 = REG();
			[[maybe_unused]] const auto & system = reg.get<Core::Struct::Topology>( p_ent );
			Core::Struct::IndexRangeList  atoms	 = Helper::System::getAtomRangeList<ITEM>( p_ent, p_ranges );
			const bool					  isCustomScheme
				= p_scheme == Renderer::E_COLOR_SCHEME::CUSTOM || p_scheme == Renderer::E_COLOR_SCHEME::CARBON_CUSTOM;

			assert( p_scheme != Renderer::E_COLOR_SCHEME::PROPERTY );
			assert(
				( isCustomScheme && p_colorIndex.has_value() ) || ( not isCustomScheme && not p_colorIndex.has_value() )
			);

			reg.patch<App::System::Color>(
				p_ent,
				[ & ]( App::System::Color & p_color )
				{
					_removeAtoms( p_color, atoms );

					if ( isCustomScheme )
					{
						assert( p_colorIndex.has_value() );
						assert( *p_colorIndex >= Renderer::Color::LAYOUT_OFFSET_CUSTOM );
						assert(
							*p_colorIndex < Renderer::Color::LAYOUT_OFFSET_CUSTOM + Renderer::Color::LAYOUT_COUNT_CUSTOM
						);

						auto & targetColorAtoms = p_scheme == Renderer::E_COLOR_SCHEME::CUSTOM
													  ? p_color.customColorAtoms
													  : p_color.carbonCustomColorAtoms;
						targetColorAtoms[ *p_colorIndex ].mergeInPlace( atoms );
					}
					else
					{
						p_color.colorSchemeAtoms[ p_scheme ].mergeInPlace( atoms );
					}

					assert( Helper::System::countAssignedColorAtoms( p_color ) == system.getAtomCount() );
				}
			);
		}

		void _addItem(
			const Entity							  p_ent,
			const Core::Struct::E_SYSTEM_ITEM		  p_item,
			const Renderer::E_COLOR_SCHEME			  p_scheme,
			const Core::Struct::IndexRangeList &	  p_ranges,
			const std::optional<Renderer::ColorIndex> p_colorIndex
		)
		{
			switch ( p_item )
			{
			case Core::Struct::E_SYSTEM_ITEM::SYSTEM:
				_add<Core::Struct::E_SYSTEM_ITEM::SYSTEM>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::CATEGORY:
				_add<Core::Struct::E_SYSTEM_ITEM::CATEGORY>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::CHAIN:
				_add<Core::Struct::E_SYSTEM_ITEM::CHAIN>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::RESIDUE:
				_add<Core::Struct::E_SYSTEM_ITEM::RESIDUE>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::ATOM:
				_add<Core::Struct::E_SYSTEM_ITEM::ATOM>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			default: assert( false && "Unhandled E_SYSTEM_ITEM type in AddItem action." ); break;
			}
		}

		void _addSelected(
			const Renderer::E_COLOR_SCHEME			  p_scheme,
			const std::optional<Renderer::ColorIndex> p_colorIndex
		)
		{
			REG().view<App::System::Selection, App::System::Color>().each(
				[ p_scheme, p_colorIndex ](
					const Entity p_ent, const App::System::Selection & p_selection, const App::System::Color & p_color
				)
				{
					const Core::Struct::IndexRangeList ranges = p_selection.atoms.toRangeList<Index>();
					if ( ranges.isEmpty() )
					{
						return;
					}

					_add<Core::Struct::E_SYSTEM_ITEM::ATOM>( p_ent, p_scheme, ranges, p_colorIndex );
				}
			);
		}

		template<Core::Struct::E_SYSTEM_ITEM ITEM>
		void _addSecondaryStructure(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges,
			const std::optional<Renderer::ColorIndex>		   p_colorIndex
		)
		{
			auto &						  reg	   = REG();
			[[maybe_unused]] const auto & system   = reg.get<Core::Struct::Topology>( p_ent );
			Core::Struct::IndexRangeList  residues = Helper::System::getResidueRangeList<ITEM>( p_ent, p_ranges );
			const bool isCustomScheme			   = p_scheme == Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE::CUSTOM;

			assert(
				( isCustomScheme && p_colorIndex.has_value() ) || ( not isCustomScheme && not p_colorIndex.has_value() )
			);

			reg.patch<App::System::Color>(
				p_ent,
				[ & ]( App::System::Color & p_color )
				{
					if ( isCustomScheme )
					{
						assert( p_colorIndex.has_value() );
						assert( *p_colorIndex >= Renderer::Color::LAYOUT_OFFSET_CUSTOM );
						assert(
							*p_colorIndex < Renderer::Color::LAYOUT_OFFSET_CUSTOM + Renderer::Color::LAYOUT_COUNT_CUSTOM
						);

						if ( not p_color.customSecondaryStructureColorResidues.contains( *p_colorIndex ) )
						{
							p_color.customSecondaryStructureColorResidues.emplace(
								*p_colorIndex, Core::Struct::IndexRangeList()
							);
						}

						for ( auto & [ _, rangeList ] : p_color.colorSchemeSecondaryStructureResidues )
						{
							rangeList.substractInPlace( residues );
						}

						for ( auto & [ colorIndex, rangeList ] : p_color.customSecondaryStructureColorResidues )
						{
							if ( colorIndex == *p_colorIndex )
							{
								rangeList.mergeInPlace( residues );
							}
							else
							{
								rangeList.substractInPlace( residues );
							}
						}

						assert(
							Helper::System::countAssignedSecondaryStructureResidues( p_color )
							== system.getResidueCount()
						);
						return;
					}

					if ( not p_color.colorSchemeSecondaryStructureResidues.contains( p_scheme ) )
					{
						p_color.colorSchemeSecondaryStructureResidues.emplace(
							p_scheme, Core::Struct::IndexRangeList()
						);
					}

					[[maybe_unused]] size_t count = 0;
					for ( auto & [ scheme, rangeList ] : p_color.colorSchemeSecondaryStructureResidues )
					{
						if ( scheme == p_scheme )
						{
							rangeList.mergeInPlace( residues );
						}
						else
						{
							rangeList.substractInPlace( residues );
						}

						count += rangeList.count();
					}
					for ( auto & [ _, rangeList ] : p_color.customSecondaryStructureColorResidues )
					{
						rangeList.substractInPlace( residues );
						count += rangeList.count();
					}

					assert( count == system.getResidueCount() );
				}
			);
		}

		void _addSecondaryStructureItem(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges,
			const std::optional<Renderer::ColorIndex>		   p_colorIndex
		)
		{
			switch ( p_item )
			{
			case Core::Struct::E_SYSTEM_ITEM::SYSTEM:
				_addSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::SYSTEM>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::CATEGORY:
				_addSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::CATEGORY>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::CHAIN:
				_addSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::CHAIN>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::RESIDUE:
				_addSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::RESIDUE>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			case Core::Struct::E_SYSTEM_ITEM::ATOM:
				_addSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::ATOM>( p_ent, p_scheme, p_ranges, p_colorIndex );
				break;
			default: assert( false && "Unhandled E_SYSTEM_ITEM type in AddSecondaryStructureItem action." ); break;
			}
		}
	} // namespace

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity						 p_ent,
		const Renderer::E_COLOR_SCHEME		 p_scheme,
		const Core::Struct::IndexRangeList & p_ranges
	)
	{ _add<ITEM>( p_ent, p_scheme, p_ranges, std::nullopt ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity					 p_ent,
		const Renderer::E_COLOR_SCHEME	 p_scheme,
		const Core::Struct::IndexRange & p_range
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_range ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity				   p_ent,
		const Renderer::E_COLOR_SCHEME p_scheme,
		const std::vector<Index> &	   p_values
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_values ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute( const Entity p_ent, const Renderer::E_COLOR_SCHEME p_scheme, const Index p_value )
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_value ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity						 p_ent,
		const Renderer::E_COLOR_SCHEME		 p_scheme,
		const Core::Struct::IndexRangeList & p_ranges,
		const Renderer::ColorIndex			 p_colorIndex
	)
	{ _add<ITEM>( p_ent, p_scheme, p_ranges, p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity					 p_ent,
		const Renderer::E_COLOR_SCHEME	 p_scheme,
		const Core::Struct::IndexRange & p_range,
		const Renderer::ColorIndex		 p_colorIndex
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_range ), p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity				   p_ent,
		const Renderer::E_COLOR_SCHEME p_scheme,
		const std::vector<Index> &	   p_values,
		const Renderer::ColorIndex	   p_colorIndex
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_values ), p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity				   p_ent,
		const Renderer::E_COLOR_SCHEME p_scheme,
		const Index					   p_value,
		const Renderer::ColorIndex	   p_colorIndex
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_value ), p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity						   p_ent,
		const Renderer::Color::PropertyColor & p_propertyColor,
		const Core::Struct::IndexRangeList &   p_ranges
	)
	{
		auto &						  reg	 = REG();
		[[maybe_unused]] const auto & system = reg.get<Core::Struct::Topology>( p_ent );
		Core::Struct::IndexRangeList  atoms	 = Helper::System::getAtomRangeList<ITEM>( p_ent, p_ranges );

		assert(
			p_propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::ATOM
			|| p_propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::RESIDUE
		);

		reg.patch<App::System::Color>(
			p_ent,
			[ & ]( App::System::Color & p_color )
			{
				_removeAtoms( p_color, atoms );
				p_color.propertyColorAtoms[ p_propertyColor ].mergeInPlace( atoms );

				assert( Helper::System::countAssignedColorAtoms( p_color ) == system.getAtomCount() );
			}
		);
	}

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity						   p_ent,
		const Renderer::Color::PropertyColor & p_propertyColor,
		const Core::Struct::IndexRange &	   p_range
	)
	{ execute( p_ent, p_propertyColor, Core::Struct::IndexRangeList( p_range ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void Add<ITEM>::execute(
		const Entity						   p_ent,
		const Renderer::Color::PropertyColor & p_propertyColor,
		const Index							   p_value
	)
	{ execute( p_ent, p_propertyColor, Core::Struct::IndexRangeList( p_value ) ); }

	template struct Add<Core::Struct::E_SYSTEM_ITEM::SYSTEM>;
	template struct Add<Core::Struct::E_SYSTEM_ITEM::CATEGORY>;
	template struct Add<Core::Struct::E_SYSTEM_ITEM::CHAIN>;
	template struct Add<Core::Struct::E_SYSTEM_ITEM::RESIDUE>;
	template struct Add<Core::Struct::E_SYSTEM_ITEM::ATOM>;

	void AddItem::execute(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const Renderer::E_COLOR_SCHEME		 p_scheme,
		const Core::Struct::IndexRangeList & p_ranges
	)
	{ _addItem( p_ent, p_item, p_scheme, p_ranges, std::nullopt ); }

	void AddItem::execute(
		const Entity					  p_ent,
		const Core::Struct::E_SYSTEM_ITEM p_item,
		const Renderer::E_COLOR_SCHEME	  p_scheme,
		const Core::Struct::IndexRange &  p_range
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_range ) ); }

	void AddItem::execute(
		const Entity					  p_ent,
		const Core::Struct::E_SYSTEM_ITEM p_item,
		const Renderer::E_COLOR_SCHEME	  p_scheme,
		const std::vector<Index> &		  p_values
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_values ) ); }

	void AddItem::execute(
		const Entity					  p_ent,
		const Core::Struct::E_SYSTEM_ITEM p_item,
		const Renderer::E_COLOR_SCHEME	  p_scheme,
		const Index						  p_value
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_value ) ); }

	void AddItem::execute(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const Renderer::E_COLOR_SCHEME		 p_scheme,
		const Core::Struct::IndexRangeList & p_ranges,
		const Renderer::ColorIndex			 p_colorIndex
	)
	{ _addItem( p_ent, p_item, p_scheme, p_ranges, p_colorIndex ); }

	void AddItem::execute(
		const Entity					  p_ent,
		const Core::Struct::E_SYSTEM_ITEM p_item,
		const Renderer::E_COLOR_SCHEME	  p_scheme,
		const Core::Struct::IndexRange &  p_range,
		const Renderer::ColorIndex		  p_colorIndex
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_range ), p_colorIndex ); }

	void AddItem::execute(
		const Entity					  p_ent,
		const Core::Struct::E_SYSTEM_ITEM p_item,
		const Renderer::E_COLOR_SCHEME	  p_scheme,
		const std::vector<Index> &		  p_values,
		const Renderer::ColorIndex		  p_colorIndex
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_values ), p_colorIndex ); }

	void AddItem::execute(
		const Entity					  p_ent,
		const Core::Struct::E_SYSTEM_ITEM p_item,
		const Renderer::E_COLOR_SCHEME	  p_scheme,
		const Index						  p_value,
		const Renderer::ColorIndex		  p_colorIndex
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_value ), p_colorIndex ); }

	void AddItem::execute(
		const Entity						   p_ent,
		const Core::Struct::E_SYSTEM_ITEM	   p_item,
		const Renderer::Color::PropertyColor & p_propertyColor,
		const Core::Struct::IndexRangeList &   p_ranges
	)
	{
		switch ( p_item )
		{
		case Core::Struct::E_SYSTEM_ITEM::SYSTEM:
			Add<Core::Struct::E_SYSTEM_ITEM::SYSTEM>().execute( p_ent, p_propertyColor, p_ranges );
			break;
		case Core::Struct::E_SYSTEM_ITEM::CATEGORY:
			Add<Core::Struct::E_SYSTEM_ITEM::CATEGORY>().execute( p_ent, p_propertyColor, p_ranges );
			break;
		case Core::Struct::E_SYSTEM_ITEM::CHAIN:
			Add<Core::Struct::E_SYSTEM_ITEM::CHAIN>().execute( p_ent, p_propertyColor, p_ranges );
			break;
		case Core::Struct::E_SYSTEM_ITEM::RESIDUE:
			Add<Core::Struct::E_SYSTEM_ITEM::RESIDUE>().execute( p_ent, p_propertyColor, p_ranges );
			break;
		case Core::Struct::E_SYSTEM_ITEM::ATOM:
			Add<Core::Struct::E_SYSTEM_ITEM::ATOM>().execute( p_ent, p_propertyColor, p_ranges );
			break;
		default: assert( false && "Unhandled E_SYSTEM_ITEM type in AddItem action." ); break;
		}
	}

	void AddItem::execute(
		const Entity						   p_ent,
		const Core::Struct::E_SYSTEM_ITEM	   p_item,
		const Renderer::Color::PropertyColor & p_propertyColor,
		const Index							   p_value
	)
	{ execute( p_ent, p_item, p_propertyColor, Core::Struct::IndexRangeList( p_value ) ); }

	void AddSelected::execute( const Renderer::E_COLOR_SCHEME p_scheme ) { _addSelected( p_scheme, std::nullopt ); }

	void AddSelected::execute( const Renderer::E_COLOR_SCHEME p_scheme, const Renderer::ColorIndex p_colorIndex )
	{ _addSelected( p_scheme, p_colorIndex ); }

	void AddSelected::execute( const Renderer::Color::PropertyColor & p_propertyColor )
	{
		REG().view<App::System::Selection, App::System::Color>().each(
			[ &p_propertyColor ](
				const Entity p_ent, const App::System::Selection & p_selection, const App::System::Color & p_color
			)
			{
				if ( not Helper::Property::isNumericProperty( p_ent, p_propertyColor.scope, p_propertyColor.property ) )
				{
					return;
				}

				const Core::Struct::IndexRangeList ranges = p_selection.atoms.toRangeList<Index>();
				if ( ranges.isEmpty() )
				{
					return;
				}

				Add<Core::Struct::E_SYSTEM_ITEM::ATOM>().execute( p_ent, p_propertyColor, ranges );
			}
		);
	}

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRangeList &			   p_ranges
	)
	{ _addSecondaryStructure<ITEM>( p_ent, p_scheme, p_ranges, std::nullopt ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRange &				   p_range
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_range ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const std::vector<Index> &						   p_values
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_values ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Index										   p_value
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_value ) ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRangeList &			   p_ranges,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ _addSecondaryStructure<ITEM>( p_ent, p_scheme, p_ranges, p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRange &				   p_range,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_range ), p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const std::vector<Index> &						   p_values,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_values ), p_colorIndex ); }

	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	void AddSecondaryStructure<ITEM>::execute(
		const Entity									   p_ent,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Index										   p_value,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ execute( p_ent, p_scheme, Core::Struct::IndexRangeList( p_value ), p_colorIndex ); }

	template struct AddSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::SYSTEM>;
	template struct AddSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::CATEGORY>;
	template struct AddSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::CHAIN>;
	template struct AddSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::RESIDUE>;
	template struct AddSecondaryStructure<Core::Struct::E_SYSTEM_ITEM::ATOM>;

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRangeList &			   p_ranges
	)
	{ _addSecondaryStructureItem( p_ent, p_item, p_scheme, p_ranges, std::nullopt ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRange &				   p_range
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_range ) ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const std::vector<Index> &						   p_values
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_values ) ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Index										   p_value
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_value ) ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRangeList &			   p_ranges,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ _addSecondaryStructureItem( p_ent, p_item, p_scheme, p_ranges, p_colorIndex ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRange &				   p_range,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_range ), p_colorIndex ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const std::vector<Index> &						   p_values,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_values ), p_colorIndex ); }

	void AddSecondaryStructureItem::execute(
		const Entity									   p_ent,
		const Core::Struct::E_SYSTEM_ITEM				   p_item,
		const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Index										   p_value,
		const Renderer::ColorIndex						   p_colorIndex
	)
	{ execute( p_ent, p_item, p_scheme, Core::Struct::IndexRangeList( p_value ), p_colorIndex ); }

} // namespace VTX::App::Action::Color
