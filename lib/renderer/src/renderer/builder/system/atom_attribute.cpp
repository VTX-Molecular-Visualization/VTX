#include "renderer/builder/system/atom_attribute.hpp"
#include <algorithm>
#include <cassert>
#include <optional>
#include <type_traits>
#include <util/constants.hpp>
#include <util/enum.hpp>
#include <util/math.hpp>
#include <variant>

namespace VTX::Renderer::Builder::System
{
	namespace
	{
		size_t _applyPropertyColors( std::vector<PaletteIndex> & p_atoms, const Cache::System & p_system )
		{
			if ( not p_system.data.propertyColorAtoms )
			{
				return 0;
			}

			const Core::Struct::Topology & topology = *p_system.data.topology;
			const PaletteIndex unknown = static_cast<PaletteIndex>( Color::E_LAYOUT_COLOR_INDEX::ATOM_UNKNOWN );
			size_t			   count   = 0;

			for ( const auto & entry : *p_system.data.propertyColorAtoms )
			{
				const Color::PropertyColor & propertyColor = entry.first;
				const IndexRangeList &		 ranges		   = entry.second;
				const bool isResidueScope = propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::RESIDUE;

				assert( isResidueScope || propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::ATOM );

				count += ranges.count();
				for ( const Index atom : ranges )
				{
					p_atoms[ atom ] = unknown;
				}

				if ( not p_system.data.properties )
				{
					continue;
				}

				const auto & propertyValues
					= isResidueScope ? p_system.data.properties->residues : p_system.data.properties->atoms;
				const auto it = propertyValues.find( propertyColor.property );
				if ( it == propertyValues.end() )
				{
					continue;
				}

				std::visit(
					[ & ]( const auto & p_values )
					{
						using T = typename std::decay_t<decltype( p_values )>::value_type;

						if constexpr ( std::is_arithmetic_v<T> )
						{
							const auto getValue = [ & ]( const Index p_atom ) -> std::optional<double>
							{
								const size_t index = isResidueScope ? topology.atomResidueIndexes[ p_atom ] : p_atom;
								if ( index >= p_values.size() )
								{
									return std::nullopt;
								}

								const double value = static_cast<double>( p_values[ index ] );
								if ( Util::Math::isnan( value ) || Util::Math::isinf( value ) )
								{
									return std::nullopt;
								}

								if ( propertyColor.scale == E_GRADIENT_SCALE::LOG )
								{
									if ( value <= 0. )
									{
										return std::nullopt;
									}

									return Util::Math::log( value );
								}

								return value;
							};

							double min = TypeMax<double>;
							double max = TypeLowest<double>;
							for ( const Index atom : ranges )
							{
								const std::optional<double> value = getValue( atom );
								if ( value )
								{
									min = std::min( min, *value );
									max = std::max( max, *value );
								}
							}

							const double halfExtent = 0.5 * max - 0.5 * min;
							for ( const Index atom : ranges )
							{
								const std::optional<double> value = getValue( atom );
								if ( not value )
								{
									continue;
								}

								const double t
									= halfExtent > 0. ? ( 0.5 * *value - 0.5 * min ) / halfExtent : 0.5;
								const ColorIndex color = static_cast<ColorIndex>(
									Util::Math::round( t * static_cast<double>( Color::COLOR_LAYOUT_SIZE - 1 ) )
								);
								p_atoms[ atom ] = Color::getPaletteIndex( propertyColor.gradient, color );
							}
						}
					},
					it->second
				);
			}

			return count;
		}
	} // namespace

	std::vector<PaletteIndex> AtomAttribute::buildColors( const Cache::System & p_system )
	{
		const Core::Struct::Topology & data = *p_system.data.topology;
		std::vector<PaletteIndex>	   atoms( data.getAtomCount() );
		[[maybe_unused]] size_t		   count = 0;

		for ( const auto & [ scheme, ranges ] : *p_system.data.colorSchemeAtoms )
		{
			if ( scheme == E_COLOR_SCHEME::ATOM )
			{
				for ( const Index atom : ranges )
				{
					atoms[ atom ] = Color::getColorIndex( data.getAtomSymbol( atom ) );
				}
			}
			else if ( scheme == E_COLOR_SCHEME::CARBON_CHAIN )
			{
				for ( const Index atom : ranges )
				{
					const Index chain = data.getAtomChainIndex( atom );
					atoms[ atom ]
						= Color::getCarbonChainColorIndex( data.getAtomSymbol( atom ), data.getChainName( chain ) );
				}
			}
			else if ( scheme == E_COLOR_SCHEME::RESIDUE )
			{
				for ( const Index atom : ranges )
				{
					const Index residue = data.atomResidueIndexes[ atom ];
					atoms[ atom ]		= Color::getColorIndex( data.getResidueSymbol( residue ) );
				}
			}
			else if ( scheme == E_COLOR_SCHEME::CHAIN )
			{
				for ( const Index atom : ranges )
				{
					const Index chain = data.getAtomChainIndex( atom );
					atoms[ atom ]	  = Color::getColorIndex( data.getChainName( chain ) );
				}
			}
			else
			{
				assert( false && "Unsupported renderer atom color scheme." );
			}

			count += ranges.count();
		}
		for ( const auto & [ colorIndex, ranges ] : *p_system.data.customColorAtoms )
		{
			for ( const Index atom : ranges )
			{
				atoms[ atom ] = colorIndex;
			}
			count += ranges.count();
		}
		for ( const auto & [ colorIndex, ranges ] : *p_system.data.carbonCustomColorAtoms )
		{
			for ( const Index atom : ranges )
			{
				atoms[ atom ] = Color::getCarbonCustomColorIndex( data.getAtomSymbol( atom ), colorIndex );
			}
			count += ranges.count();
		}
		count += _applyPropertyColors( atoms, p_system );

		assert( count == data.getAtomCount() );

		return atoms;
	}

	std::vector<RepresentationIndex> AtomAttribute::buildRepresentations( const Cache::System & p_system )
	{
		constexpr RepresentationIndex invalidRepresentation = TypeMax<RepresentationIndex>;

		std::vector<RepresentationIndex> atoms( p_system.data.topology->getAtomCount(), invalidRepresentation );
		[[maybe_unused]] size_t			 count = 0;
		for ( const auto & [ preset, ranges ] : *p_system.data.presetAtoms )
		{
			const RepresentationIndex representation = representationIndex( p_system, preset );

			for ( auto it = ranges.rangeBegin(); it != ranges.rangeEnd(); ++it )
			{
				assert( it->getLast() <= atoms.size() );
				for ( Index atom = it->getFirst(); atom < it->getLast(); ++atom )
				{
					assert( atoms[ atom ] == invalidRepresentation );
					atoms[ atom ] = representation;
				}
			}
			count += ranges.count();
		}

		assert( count == p_system.data.topology->getAtomCount() );

		return atoms;
	}

	std::vector<Flag> AtomAttribute::buildFlags( const Cache::System & p_system )
	{
		std::vector<Flag> atomFlags( p_system.data.topology->getAtomCount(), 0 );
		p_system.data.selection->forEachSetBit(
			[ & ]( const size_t p_atom ) { atomFlags[ p_atom ] |= toUnderlying( E_ELEMENT_FLAGS::SELECTION ); }
		);

		return atomFlags;
	}

	RepresentationIndex AtomAttribute::representationIndex( const Cache::System & p_system, const Entity p_preset )
	{
		const auto representationIt = p_system.data.representationHandles->find( p_preset );
		assert( representationIt != p_system.data.representationHandles->end() );
		assert( representationIt->second < TypeMax<RepresentationIndex> );

		return static_cast<RepresentationIndex>( representationIt->second );
	}
} // namespace VTX::Renderer::Builder::System
