#include "renderer/builder/system/residue_attribute.hpp"
#include <cassert>
#include <util/enum.hpp>
#include <util/math.hpp>

namespace VTX::Renderer::Builder::System
{
	namespace
	{
		template<typename T, typename F>
		std::vector<T> _gather( const ResidueAttribute::Construction & p_construction, F && p_value )
		{
			std::vector<T> values( p_construction.residues.size() );
			for ( size_t i = 0; i < values.size(); ++i )
			{
				values[ i ] = p_value( p_construction.residues[ i ] );
			}

			return values;
		}
	} // namespace

	std::vector<UID32> ResidueAttribute::buildIds(
		const Util::Math::Range<UID32> & p_residueUids,
		const Construction &			 p_construction
	)
	{
		return _gather<UID32>(
			p_construction,
			[ & ]( const Construction::Data & p_residue ) { return p_residueUids.first + p_residue.index; }
		);
	}

	std::vector<uint8_t> ResidueAttribute::buildTypes(
		const Core::Struct::Topology & p_topology,
		const Construction &		   p_construction
	)
	{
		const auto & secondaryStructures = p_topology.residueSecondaryStructureTypes;

		return _gather<uint8_t>(
			p_construction,
			[ & ]( const Construction::Data & p_residue )
			{ return toUnderlying( secondaryStructures[ p_residue.index ] ); }
		);
	}

	std::vector<PaletteIndex> ResidueAttribute::buildColors(
		const Source::System & p_source,
		const Source::Key	   p_system,
		const Construction &   p_construction
	)
	{
		std::vector<PaletteIndex> topologyColors( p_source.topology( p_system ).getResidueCount() );
		p_source.fillResidueColors( p_system, topologyColors );

		return _gather<PaletteIndex>(
			p_construction, [ & ]( const Construction::Data & p_residue ) { return topologyColors[ p_residue.index ]; }
		);
	}

	std::vector<RepresentationIndex> ResidueAttribute::buildRepresentations(
		const Construction &				 p_construction,
		std::span<const RepresentationIndex> p_atomRepresentations
	)
	{
		return _gather<RepresentationIndex>(
			p_construction,
			[ & ]( const Construction::Data & p_residue )
			{
				assert( p_residue.ca < p_atomRepresentations.size() );
				return p_atomRepresentations[ p_residue.ca ];
			}
		);
	}

	std::vector<Layout::Flag> ResidueAttribute::buildFlags(
		const Construction &		  p_construction,
		std::span<const Layout::Flag> p_atomFlags
	)
	{
		constexpr Layout::Flag selection = toUnderlying( Layout::E_ELEMENT_FLAGS::SELECTION );

		return _gather<Layout::Flag>(
			p_construction,
			[ & ]( const Construction::Data & p_residue ) -> Layout::Flag
			{
				assert( p_residue.ca < p_atomFlags.size() );
				return ( p_atomFlags[ p_residue.ca ] & selection ) ? selection : 0;
			}
		);
	}

	std::vector<Vec4f> ResidueAttribute::buildPositions(
		const Construction &   p_construction,
		std::span<const Vec3f> p_positions
	)
	{
		std::vector<Vec4f> positions( p_construction.residues.size() );
		for ( Index i = 0; i < positions.size(); ++i )
		{
			positions[ i ] = Vec4f( p_positions[ p_construction.residues[ i ].ca ], i );
		}

		return positions;
	}

	std::vector<Vec3f> ResidueAttribute::buildDirections(
		const Construction &   p_construction,
		std::span<const Vec3f> p_positions
	)
	{
		std::vector<Vec3f> directions( p_construction.residues.size() );
		for ( Index i = 0; i < directions.size(); ++i )
		{
			const Vec3f & positionCA   = p_positions[ p_construction.residues[ i ].ca ];
			const Vec3f & positionO	   = p_positions[ p_construction.residues[ i ].o ];
			const Vec3f	  directionCAO = Util::Math::normalize( positionO - positionCA );

			directions[ i ] = directionCAO;

			if ( i > 0 )
			{
				const Vec3f & prevDirection = directions[ i - 1 ];
				if ( Util::Math::dot( directionCAO, prevDirection ) < 0.f )
				{
					directions[ i ] = -directionCAO;
				}
			}
		}

		return directions;
	}
} // namespace VTX::Renderer::Builder::System
