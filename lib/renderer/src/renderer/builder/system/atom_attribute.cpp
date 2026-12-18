#include "renderer/builder/system/atom_attribute.hpp"
#include <cassert>
#include <util/constants.hpp>
#include <util/enum.hpp>

namespace VTX::Renderer::Builder::System
{
	std::vector<PaletteIndex> AtomAttribute::buildColors( const Source::System & p_source, const Source::Key p_system )
	{
		std::vector<PaletteIndex> atoms( p_source.topology( p_system ).getAtomCount() );
		p_source.fillAtomColors( p_system, atoms );

		return atoms;
	}

	std::vector<RepresentationIndex> AtomAttribute::buildRepresentations(
		const Source::System &	p_source,
		const Source::Key		p_system,
		const Representations & p_representations
	)
	{
		constexpr RepresentationIndex invalidRepresentation = TypeMax<RepresentationIndex>;

		const Index						 atomCount = p_source.topology( p_system ).getAtomCount();
		std::vector<RepresentationIndex> atoms( atomCount, invalidRepresentation );
		[[maybe_unused]] size_t			 count = 0;
		p_source.forEachRepresentationRange(
			p_system,
			[ & ]( const Source::Key p_preset, const Core::Struct::IndexRangeList & p_ranges )
			{
				const RepresentationIndex representation = representationIndex( p_representations, p_preset );

				for ( auto it = p_ranges.rangeBegin(); it != p_ranges.rangeEnd(); ++it )
				{
					assert( it->getLast() <= atoms.size() );
					for ( Index atom = it->getFirst(); atom < it->getLast(); ++atom )
					{
						assert( atoms[ atom ] == invalidRepresentation );
						atoms[ atom ] = representation;
					}
				}
				count += p_ranges.count();
			}
		);

		assert( count == atomCount );

		return atoms;
	}

	std::vector<Layout::Flag> AtomAttribute::buildFlags( const Source::System & p_source, const Source::Key p_system )
	{
		std::vector<Layout::Flag> atomFlags( p_source.topology( p_system ).getAtomCount(), 0 );
		p_source.selection( p_system ).forEachSetBit(
			[ & ]( const size_t p_atom ) { atomFlags[ p_atom ] |= toUnderlying( Layout::E_ELEMENT_FLAGS::SELECTION ); }
		);

		return atomFlags;
	}

	RepresentationIndex AtomAttribute::representationIndex(
		const Representations & p_representations,
		const Source::Key		p_representation
	)
	{
		assert( p_representations.contains( p_representation ) );

		const Desc::Handle handle = p_representations.handle( p_representation );
		assert( handle < TypeMax<RepresentationIndex> );

		return static_cast<RepresentationIndex>( handle );
	}
} // namespace VTX::Renderer::Builder::System
