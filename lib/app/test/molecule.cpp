#include <app/action/io.hpp>
#include <app/fixture.hpp>
#include <app/helper/system.hpp>
#include <app/services.hpp>
#include <catch2/catch_test_macros.hpp>
#include <core/struct/molecule.hpp>
#include <ranges>
#include <unordered_set>
#include <util/action_manager.hpp>

namespace
{
	struct TestMoleculeResults
	{
		bool atomCount	   = false;
		bool moleculeCount = false;
		bool noBonds	   = false;
	};

	struct TestMoleculeArgs
	{
		std::string_view fileName;
		VTX::Index		 expectedAtomCount	   = 0;
		VTX::Index		 expectedMoleculeCount = 0;
		bool			 expectedNoBonds	   = false;
	};

	void testMolecule( const TestMoleculeArgs & p_args, TestMoleculeResults & p_results )
	{
		using namespace VTX;
		const App::Fixture app;

		App::ACTION().execute<App::Action::IO::LoadSystem>(
			VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / p_args.fileName )
		);

		for ( auto & it_entity : App::REG().view<VTX::Core::Struct::Molecules>() )
		{
			auto & mol				= App::REG().get<VTX::Core::Struct::Molecules>( it_entity );
			p_results.noBonds		= ( mol.noBonds == p_args.expectedNoBonds );
			p_results.moleculeCount = ( mol.molecules.size() == p_args.expectedMoleculeCount );

			Index atomCount = 0;
			for ( const auto & it_mol : mol.molecules )
			{
				atomCount += it_mol.count();
			}

			auto &									  topol = App::REG().get<VTX::Core::Struct::Topology>( it_entity );
			std::vector<Index>						  atoms;
			std::vector<Core::Struct::IndexRangeList> originalAtomIdsMolecules;
			for ( const auto & it_molecule : mol.molecules )
			{
				Core::Struct::IndexRangeList originalAtomIdsMolecule;
				for ( const auto & it_atomIdx : it_molecule )
				{
					atoms.emplace_back( topol.atomOriginalIndexes.value()[ it_atomIdx ] );
					originalAtomIdsMolecule.addValue( topol.atomOriginalIndexes.value()[ it_atomIdx ] );
				}
				originalAtomIdsMolecules.emplace_back( std::move( originalAtomIdsMolecule ) );
			}
			std::ranges::sort( atoms );
			std::unordered_set<Index> unique_atoms;
			std::vector<Index>		  atomDuplicates;
			for ( const auto & it_atom : atoms )
			{
				if ( unique_atoms.contains( it_atom ) )
				{
					atomDuplicates.emplace_back( it_atom );
				}
				else
				{
					unique_atoms.emplace( it_atom );
				}
			}

			p_results.atomCount = ( atomCount == p_args.expectedAtomCount );
		}
	}
} // namespace

TEST_CASE( "VTX_APP - Molecule parsing - 1AGA", "[molecule][1aga]" )
{
	TestMoleculeResults results;
	testMolecule(
		TestMoleculeArgs {
			.fileName = "1AGA.mmtf", .expectedAtomCount = 126, .expectedMoleculeCount = 2, .expectedNoBonds = false },
		results
	);
	CHECK( results.atomCount );
	CHECK( results.moleculeCount );
	CHECK( results.noBonds );
}

TEST_CASE( "VTX_APP - Molecule parsing - 2qwo", "[molecule][2qwo][pdb]" )
{
	// This one may be subject to controversy in the future as the bonding pattern with the dative bonds is not carried
	// the same way in other file formats. Opening the PDB file and the bcif default download file format yield
	// different results in terms of what is considered to be molecules.
	TestMoleculeResults results;

	testMolecule(
		TestMoleculeArgs {
			.fileName = "2qwo.pdb", .expectedAtomCount = 3793, .expectedMoleculeCount = 4, .expectedNoBonds = false },
		results
	);
	CHECK( results.atomCount );
	CHECK( results.moleculeCount );
	CHECK( results.noBonds );
}

TEST_CASE( "VTX_APP - Molecule parsing - 2qwo", "[molecule][2qwo][bcif]" )
{
	TestMoleculeResults results;

	testMolecule(
		TestMoleculeArgs { .fileName			  = "2qwo.bcif.gz",
						   .expectedAtomCount	  = 3793,
						   .expectedMoleculeCount = 6,
						   .expectedNoBonds		  = false },
		results
	);
	CHECK( results.atomCount );
	CHECK( results.moleculeCount );
	CHECK( results.noBonds );
}
