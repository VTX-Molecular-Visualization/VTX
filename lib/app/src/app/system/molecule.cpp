#include <app/system/molecule.hpp>
#include <core/struct/topology.hpp>
#include <unordered_map>
#include <unordered_set>

namespace VTX::App::System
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
		std::unordered_map<Index, IndexRangeList *> molecules;
		std::list<IndexRangeList>					moleculeList;
		for ( size_t it_bondIdx = 0; it_bondIdx < p_topology.bondPairAtomIndexes.size() - 1; it_bondIdx += 2 )
		{
			const Index &firstAtom	= p_topology.bondPairAtomIndexes[ it_bondIdx ],
						secondAtom	= p_topology.bondPairAtomIndexes[ it_bondIdx + 1 ];
			bool containsFirstAtom	= molecules.contains( firstAtom );
			bool containsSecondAtom = molecules.contains( secondAtom );
			if ( containsFirstAtom and containsSecondAtom )
			{
				IndexRangeList * firstMolecule	= molecules.at( firstAtom );
				IndexRangeList * secondMolecule = molecules.at( secondAtom );
				IndexRangeList * bigMolecule
					= firstMolecule->sizeRange() > secondMolecule->sizeRange() ? firstMolecule : secondMolecule;
				IndexRangeList * smallMolecule = bigMolecule == firstMolecule ? secondMolecule : firstMolecule;
				if ( bigMolecule != smallMolecule )
				{
					bigMolecule->mergeInPlace( *smallMolecule );

					for ( const auto & it_atom : *smallMolecule )
					{
						molecules.at( it_atom ) = bigMolecule;
					}
					moleculeList.remove_if( [ smallMolecule ]( IndexRangeList & p_ref )
											{ return &p_ref == smallMolecule; } );
				}
			}
			else if ( containsFirstAtom )
			{
				IndexRangeList * molecule = molecules.at( firstAtom );
				molecule->addValue( secondAtom );
				molecules.emplace( secondAtom, molecule );
			}
			else if ( containsSecondAtom )
			{
				IndexRangeList * molecule = molecules.at( secondAtom );
				molecule->addValue( firstAtom );
				molecules.emplace( firstAtom, molecule );
			}
			else
			{
				moleculeList.emplace_back();

				IndexRangeList * newMolecule = &moleculeList.back();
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
		moleculeList.sort( []( const IndexRangeList & p_l, const IndexRangeList & p_r )
						   { return p_l.size() > p_r.size(); } );
		for ( auto & it_molecule : moleculeList )
		{
			p_molecule.molecules.emplace_back( std::move( it_molecule ) );
		}
	}
} // namespace VTX::App::System