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
				if ( containsFirstAtom and containsSecondAtom )
				{
					std::shared_ptr<IndexRangeList> & firstMolecule	 = molecules.at( firstAtom );
					std::shared_ptr<IndexRangeList>	  secondMolecule = molecules.at( secondAtom );
					if ( firstMolecule.get() != secondMolecule.get() )
					{
						firstMolecule->mergeInPlace( *secondMolecule );

						for ( const auto & it_atom : *secondMolecule.get() )
						{
							molecules.at( it_atom ) = firstMolecule;
						}
					}
				}
				else if ( containsFirstAtom )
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
			// mergeMolecules( p_molecule );
			p_molecule.molecules.sort( []( const IndexRangeList & p_l, const IndexRangeList & p_r )
									   { return p_l.size() > p_r.size(); } );
			return;
		}
	} // namespace VTX::App::System