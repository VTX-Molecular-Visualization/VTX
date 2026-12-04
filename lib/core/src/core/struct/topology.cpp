#include "core/struct/topology.hpp"
#include "core/chemdb/secondary_structure.hpp"
#include <util/constants.hpp>
#include <util/memory.hpp>

namespace VTX::Core::Struct
{
	void Topology::appendNewChain()
	{
		chainNames.emplace_back( "" );
		chainFirstResidues.emplace_back( INVALID_INDEX );
		chainResidueCounts.emplace_back( 0 );
	}

	void Topology::initChains( const Index p_count )
	{
		chainNames.resize( p_count );
		chainFirstResidues.resize( p_count, INVALID_INDEX );
		chainResidueCounts.resize( p_count, 0 );
	}

	void Topology::initResidues( const Index p_count )
	{
		for ( auto & residues : categoryResidues )
		{
			residues.clear();
		}

		residueSymbols.resize( p_count, ChemDB::Residue::SYMBOL::UNKNOWN );
		residueChainIndexes.resize( p_count, INVALID_INDEX );
		residueFirstAtomIndexes.resize( p_count, INVALID_INDEX );
		residueAtomCounts.resize( p_count, 0 );
		residueOriginalIds.resize( p_count, INVALID_INDEX );
		residueSecondaryStructureTypes.resize( p_count, ChemDB::SecondaryStructure::TYPE::UNKNOWN );
		if ( residueNameDictionary.empty() )
		{
			residueNameDictionary.emplace_back();
		}
		residueNameIds.resize( p_count, 0 );
		residueCategories.resize( p_count, ChemDB::Category::TYPE::UNKNOWN );
		residueIndexesFromOriginal.reset();
	}

	void Topology::initAtoms( const Index p_count )
	{
		atomSymbols.resize( p_count, ChemDB::Atom::SYMBOL::UNKNOWN );
		atomResidueIndexes.resize( p_count, INVALID_INDEX );
		if ( atomNameDictionary.empty() )
		{
			atomNameDictionary.emplace_back();
		}
		atomNameIds.resize( p_count, 0 );
		atomOriginalIndexes.reset();
		atomIndexesFromOriginal.reset();
	}

	void Topology::initBonds( const Index p_count )
	{
		bondOrders.resize( p_count, ChemDB::Bond::ORDER::UNKNOWN );
		bondPairAtomIndexes.resize( static_cast<size_t>( p_count ) * 2, INVALID_INDEX );
	}

	size_t dynamicMemoryUsage( const Topology & p_sys ) noexcept
	{
		using Util::Memory::dynamicMemoryUsage;

		size_t out = 0;
		// Mat4f should have dynamic allocation, right ?
		// out += dynamicMemoryUsage( p_sys.trajectory );
		out += dynamicMemoryUsage( p_sys.chainNames );
		out += dynamicMemoryUsage( p_sys.chainFirstResidues );
		out += dynamicMemoryUsage( p_sys.chainResidueCounts );
		for ( const auto & residues : p_sys.categoryResidues )
		{
			out += dynamicMemoryUsage( residues );
		}
		out += dynamicMemoryUsage( p_sys.residueCategories );
		out += dynamicMemoryUsage( p_sys.residueSymbols );
		out += dynamicMemoryUsage( p_sys.residueNameDictionary );
		out += dynamicMemoryUsage( p_sys.residueNameIds );
		out += dynamicMemoryUsage( p_sys.residueChainIndexes );
		out += dynamicMemoryUsage( p_sys.residueOriginalIds );
		out += dynamicMemoryUsage( p_sys.residueFirstAtomIndexes );
		out += dynamicMemoryUsage( p_sys.residueAtomCounts );
		out += dynamicMemoryUsage( p_sys.residueSecondaryStructureTypes );
		out += dynamicMemoryUsage( p_sys.atomSymbols );
		out += dynamicMemoryUsage( p_sys.atomResidueIndexes );
		out += dynamicMemoryUsage( p_sys.atomNameDictionary );
		out += dynamicMemoryUsage( p_sys.atomNameIds );
		out += dynamicMemoryUsage( p_sys.bondPairAtomIndexes );
		out += dynamicMemoryUsage( p_sys.bondOrders );
		if ( p_sys.atomOriginalIndexes )
		{
			out += dynamicMemoryUsage( *p_sys.atomOriginalIndexes );
		}
		if ( p_sys.atomIndexesFromOriginal )
		{
			out += dynamicMemoryUsage( *p_sys.atomIndexesFromOriginal );
		}
		if ( p_sys.residueIndexesFromOriginal )
		{
			out += dynamicMemoryUsage( *p_sys.residueIndexesFromOriginal );
		}

		return out;
	}

} // namespace VTX::Core::Struct
