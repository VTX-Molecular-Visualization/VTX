#include <app/system/molecule.hpp>
#include <core/struct/topology.hpp>
#include <memory>
#include <ranges>
#include <unordered_map>
#include <unordered_set>

namespace VTX::App::System
{
	namespace
	{
		/**
		 * @brief Look into each molecule for common atoms. Merge molecules that share at least one.
		 * @param p_molecule
		 */
		void mergeMolecules( Core::Struct::Molecules & p_molecule )
		{
			using namespace VTX::Core::Struct;
			std::list<IndexRangeList> & mergedMolecules = p_molecule.molecules;
			if ( mergedMolecules.size() > 1 )
			{
				for ( size_t it_refMoleculeIdx = 0; it_refMoleculeIdx < mergedMolecules.size() - 1; )
				{
					bool			 mergeHappened	   = false;
					IndexRangeList & referenceMolecule = *std::next( mergedMolecules.begin(), it_refMoleculeIdx );

					for ( size_t it_comparedMoleculeIdx = it_refMoleculeIdx + 1;
						  it_comparedMoleculeIdx < mergedMolecules.size();
						  it_comparedMoleculeIdx++ )
					{
						IndexRangeList & currentMolecule
							= *std::next( mergedMolecules.begin(), it_comparedMoleculeIdx );

						if ( currentMolecule.intersects( referenceMolecule ) )
						{
							referenceMolecule.mergeInPlace( currentMolecule );
							mergedMolecules.remove( currentMolecule );
							mergeHappened	  = true;
							it_refMoleculeIdx = 0;
							break;
						}
					}
					if ( not mergeHappened )
					{
						it_refMoleculeIdx++;
					}
				}
			}
		}
	} // namespace

	void parseMolecules( const Core::Struct::Topology & p_topology, Core::Struct::Molecules & p_molecule )
	{
		using namespace VTX::Core::Struct;

		p_molecule.molecules.clear();
		p_molecule.noBonds = true;
		if ( p_topology.bondPairAtomIndexes.size() == 0 )
		{
			return;
		}
		std::unordered_map<Index, std::shared_ptr<IndexRangeList>> molecules;

		for ( size_t it_bondIdx = 0; it_bondIdx < p_topology.bondPairAtomIndexes.size() - 1; it_bondIdx += 2 )
		{
			const Index &firstAtom	= p_topology.bondPairAtomIndexes[ it_bondIdx ],
						secondAtom	= p_topology.bondPairAtomIndexes[ it_bondIdx + 1 ];
			bool containsFirstAtom	= molecules.contains( firstAtom );
			bool containsSecondAtom = molecules.contains( secondAtom );
			if ( containsFirstAtom )
			{
				std::shared_ptr<IndexRangeList> & molecule = molecules.at( firstAtom );
				molecule->addValue( secondAtom );
				molecules.emplace( secondAtom, molecule );
			}
			else if ( containsSecondAtom )
			{
				std::shared_ptr<IndexRangeList> & molecule = molecules.at( secondAtom );
				molecule->addValue( firstAtom );
				molecules.emplace( firstAtom, molecule );
			}
			else
			{
				std::shared_ptr<IndexRangeList> newMolecule = std::make_shared<IndexRangeList>();
				newMolecule->addValues( { firstAtom, secondAtom } );
				molecules.emplace( firstAtom, newMolecule );
				molecules.emplace( secondAtom, newMolecule );
			}
		}
		if ( molecules.empty() )
		{
			return;
		}
		p_molecule.noBonds = false;
		std::unordered_set<IndexRangeList *> uniqueMoleculeCollection;
		for ( std::pair<const Index, std::shared_ptr<IndexRangeList>> & it_atomIdxMoleculePair : molecules )
		{
			if ( not uniqueMoleculeCollection.contains( it_atomIdxMoleculePair.second.get() ) )
			{
				uniqueMoleculeCollection.emplace( it_atomIdxMoleculePair.second.get() );
			}
		}
		for ( IndexRangeList * it_uniqueMolecule : uniqueMoleculeCollection )
		{
			p_molecule.molecules.emplace_back( std::move( *it_uniqueMolecule ) );
		}
		mergeMolecules( p_molecule );
		p_molecule.molecules.sort( []( const IndexRangeList & p_l, const IndexRangeList & p_r )
								   { return p_l.size() > p_r.size(); } );
		return;

		for ( size_t it_bondIdx = 0; it_bondIdx < p_topology.bondPairAtomIndexes.size() - 1; it_bondIdx += 2 )
		{
			const Index &firstAtom = p_topology.bondPairAtomIndexes[ it_bondIdx ],
						secondAtom = p_topology.bondPairAtomIndexes[ it_bondIdx + 1 ];

			bool mustCreateNewMolecule = true;
			for ( auto & it_molecule : p_molecule.molecules )
			{
				bool containsFirstAtom	= it_molecule.contains( firstAtom );
				bool containsSecondAtom = it_molecule.contains( secondAtom );
				if ( containsFirstAtom and containsSecondAtom )
				{
					mustCreateNewMolecule = false;
					break;
				}
				else if ( containsFirstAtom )
				{
					it_molecule.addRange( secondAtom );
					mustCreateNewMolecule = false;
					break;
				}
				else if ( containsSecondAtom )
				{
					it_molecule.addRange( firstAtom );
					mustCreateNewMolecule = false;
					break;
				}
			}

			if ( mustCreateNewMolecule ) // No molecule contains current bond. Ne need to create a new molecule
			{
				// We use emplace_front because although not garanteed, bonds from the same molecule are likely to
				// be consecutive. By inserting it up front, we reduce the likelyhood of iterating over all
				// molecules to find common atom.
				p_molecule.molecules.emplace_front(
					IndexRangeList { std::initializer_list<Index> { firstAtom, secondAtom } }
				);
			}
		}
		mergeMolecules( p_molecule );

		p_molecule.molecules.sort( []( const IndexRangeList & p_l, const IndexRangeList & p_r )
								   { return p_l.size() > p_r.size(); } );
		if ( p_molecule.molecules.size() > 0
			 and std::ranges::any_of(
				 p_molecule.molecules, []( const Core::Struct::IndexRangeList & mol ) { return mol.size() > 1; }
			 ) )
		{
			p_molecule.noBonds = false;
		}
	}
} // namespace VTX::App::System