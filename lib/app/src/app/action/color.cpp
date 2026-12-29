#include "app/action/color.hpp"
#include "app/helper/property.hpp"
#include "app/helper/system.hpp"
#include "app/preset/color_layout.hpp"
#include "app/system/color.hpp"
#include "app/system/selection.hpp"
#include <cassert>
#include <map>
#include <optional>

namespace VTX::App::Action::Color
{
	namespace
	{
		template<typename M>
		void _eraseEmptyRangeLists( M & p_map )
		{
			std::erase_if( p_map, []( const auto & p_entry ) { return p_entry.second.isEmpty(); } );
		}

		void _removeAtoms( App::System::Color & p_color, const Core::Struct::IndexRangeList & p_atoms )
		{
			App::System::forEachAtomRangeList(
				p_color,
				[ &p_atoms ]( Core::Struct::IndexRangeList & p_rangeList ) { p_rangeList.substractInPlace( p_atoms ); }
			);
			_eraseEmptyRangeLists( p_color.colorSchemeAtoms );
			_eraseEmptyRangeLists( p_color.customColorAtoms );
			_eraseEmptyRangeLists( p_color.carbonCustomColorAtoms );
			_eraseEmptyRangeLists(
				p_color.propertyColorAtoms
			);
		}

		void _add(
			const Entity							  p_ent,
			const Core::Struct::E_SYSTEM_ITEM		  p_item,
			const App::System::E_COLOR_SCHEME		  p_scheme,
			const Core::Struct::IndexRangeList &	  p_ranges,
			const std::optional<Renderer::ColorIndex> p_colorIndex
		)
		{
			auto &						  reg	 = REG();
			[[maybe_unused]] const auto & system = reg.get<Core::Struct::Topology>( p_ent );
			Core::Struct::IndexRangeList  atoms	 = Helper::System::getAtomRangeList( p_ent, p_item, p_ranges );
			const bool					  isCustomScheme
				= p_scheme == App::System::E_COLOR_SCHEME::CUSTOM
				  || p_scheme == App::System::E_COLOR_SCHEME::CARBON_CUSTOM;

			assert( p_scheme != App::System::E_COLOR_SCHEME::PROPERTY );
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
						assert( *p_colorIndex >= App::Preset::LAYOUT_OFFSET_CUSTOM );
						assert(
							*p_colorIndex < App::Preset::LAYOUT_OFFSET_CUSTOM + App::Preset::LAYOUT_COUNT_CUSTOM
						);

						auto & targetColorAtoms = p_scheme == App::System::E_COLOR_SCHEME::CUSTOM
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

		void _addSelected(
			const App::System::E_COLOR_SCHEME		  p_scheme,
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

					_add( p_ent, Core::Struct::E_SYSTEM_ITEM::ATOM, p_scheme, ranges, p_colorIndex );
				}
			);
		}

		void _addSecondaryStructure(
			const Entity										  p_ent,
			const Core::Struct::E_SYSTEM_ITEM					  p_item,
			const App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &				  p_ranges,
			const std::optional<Renderer::ColorIndex>			  p_colorIndex
		)
		{
			auto &						  reg	   = REG();
			[[maybe_unused]] const auto & system   = reg.get<Core::Struct::Topology>( p_ent );
			Core::Struct::IndexRangeList  residues = Helper::System::getResidueRangeList( p_ent, p_item, p_ranges );
			const bool isCustomScheme
				= p_scheme == App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE::CUSTOM;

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
						assert( *p_colorIndex >= App::Preset::LAYOUT_OFFSET_CUSTOM );
						assert(
							*p_colorIndex < App::Preset::LAYOUT_OFFSET_CUSTOM + App::Preset::LAYOUT_COUNT_CUSTOM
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

						_eraseEmptyRangeLists( p_color.colorSchemeSecondaryStructureResidues );
						_eraseEmptyRangeLists( p_color.customSecondaryStructureColorResidues );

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

					_eraseEmptyRangeLists( p_color.colorSchemeSecondaryStructureResidues );
					_eraseEmptyRangeLists( p_color.customSecondaryStructureColorResidues );

					assert( count == system.getResidueCount() );
				}
			);
		}
	} // namespace

	void Add::execute(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const App::System::E_COLOR_SCHEME	 p_scheme,
		const Core::Struct::IndexRangeList & p_ranges
	)
	{ _add( p_ent, p_item, p_scheme, p_ranges, std::nullopt ); }

	void Add::execute(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const App::System::E_COLOR_SCHEME	 p_scheme,
		const Core::Struct::IndexRangeList & p_ranges,
		const Renderer::ColorIndex			 p_colorIndex
	)
	{ _add( p_ent, p_item, p_scheme, p_ranges, p_colorIndex ); }

	void Add::execute(
		const Entity						 p_ent,
		const Core::Struct::E_SYSTEM_ITEM	 p_item,
		const App::System::PropertyColor &	 p_propertyColor,
		const Core::Struct::IndexRangeList & p_ranges
	)
	{
		auto &						  reg	 = REG();
		[[maybe_unused]] const auto & system = reg.get<Core::Struct::Topology>( p_ent );
		Core::Struct::IndexRangeList  atoms	 = Helper::System::getAtomRangeList( p_ent, p_item, p_ranges );

		assert(
			p_propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::ATOM
			|| p_propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::RESIDUE
			|| p_propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::MOLECULE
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

	void AddSelected::execute( const App::System::E_COLOR_SCHEME p_scheme ) { _addSelected( p_scheme, std::nullopt ); }

	void AddSelected::execute( const App::System::E_COLOR_SCHEME p_scheme, const Renderer::ColorIndex p_colorIndex )
	{ _addSelected( p_scheme, p_colorIndex ); }

	void AddSelected::execute( const App::System::PropertyColor & p_propertyColor )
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

				Add().execute( p_ent, Core::Struct::E_SYSTEM_ITEM::ATOM, p_propertyColor, ranges );
			}
		);
	}

	void AddSecondaryStructure::execute(
		const Entity										  p_ent,
		const Core::Struct::E_SYSTEM_ITEM					  p_item,
		const App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRangeList &				  p_ranges
	)
	{ _addSecondaryStructure( p_ent, p_item, p_scheme, p_ranges, std::nullopt ); }

	void AddSecondaryStructure::execute(
		const Entity										  p_ent,
		const Core::Struct::E_SYSTEM_ITEM					  p_item,
		const App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
		const Core::Struct::IndexRangeList &				  p_ranges,
		const Renderer::ColorIndex							  p_colorIndex
	)
	{ _addSecondaryStructure( p_ent, p_item, p_scheme, p_ranges, p_colorIndex ); }

} // namespace VTX::App::Action::Color
