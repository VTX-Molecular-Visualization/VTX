#include "app/helper/scene.hpp"
#include "app/services.hpp"
#include <app/action/scene.hpp>
#include <app/action/selection.hpp>
#include <app/action/visibility.hpp>
#include <app/fixture.hpp>
#include <app/helper/system.hpp>
#include <app/services.hpp>
#include <bitset>
#include <catch2/catch_test_macros.hpp>
#include <core/struct/molecule.hpp>
#include <core/struct/topology.hpp>
#include <optional>
#include <util/action_manager.hpp>
#include <vector>

namespace
{
	using namespace VTX;
	using namespace Core::Struct;
	using namespace App;
	using namespace App::Action::Selection;
	using namespace App::Action::Visibility;
	using namespace App::Helper::System;
	using namespace App::Helper::Scene;
	using namespace App::System;

	void _checkAtomRangeSelection(
		const VTX::Util::Math::BitSet & p_selection,
		const IndexRange &				p_range,
		const bool						p_selected
	)
	{
		for ( const VTX::Index atom : p_range )
		{
			CHECK( p_selection.test( atom ) == p_selected );
		}
	}

	std::optional<VTX::Index> _findResidueWithMinimumAtomCount(
		const Topology & p_topology,
		const VTX::Index p_minCount
	)
	{
		for ( VTX::Index residue = 0; residue < p_topology.getResidueCount(); ++residue )
		{
			if ( p_topology.getResidueAtomCount( residue ) >= p_minCount )
			{
				return residue;
			}
		}

		return std::nullopt;
	}
} // namespace

TEST_CASE( "VTX_APP - Selection - Extend selection to X angstrom", "[extendSelection][selection]" )
{
	using namespace VTX;
	App::Fixture app;
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "1AGA.mmtf" ) );
	Entity		 system1	= getSystemByFileName( "1AGA.mmtf" );
	const auto & selection1 = App::REG().get<App::System::Selection>( system1 );

	// Testing extendSelectionFromSelec
	Index toMask { 120 };
	App::ACTION().execute<SetVisible>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ), false );

	Index toSelect { 125 };
	App::ACTION().execute<SetSelected>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toSelect ) );

	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "2qwo.pdb" ) );
	App::ACTION().execute<App::Action::Selection::ExtendSelection>( 4.f );

	int count { 0 };
	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		const auto & selection = App::REG().get<App::System::Selection>( system );
		for ( auto it = selection.atoms.begin(); it != selection.atoms.end(); ++it )
		{
			count++;
		}
	}
	CHECK( count == 13 );
	App::ACTION().execute<SetVisible>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ) );

	App::ACTION().execute<Clear>();

	// Testing extendSelectionFromNonSelec
	Entity					 system2	= getSystemByFileName( "2qwo.pdb" );
	const auto &			 selection2 = App::REG().get<App::System::Selection>( system2 );
	Core::Struct::IndexRange range { 1, static_cast<Index>( selection2.atoms.size() ) };
	App::ACTION().execute<SetSelected>( system2, E_SYSTEM_ITEM::ATOM, IndexRangeList( range ) );

	toMask = 46;
	App::ACTION().execute<SetVisible>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ), false );
	App::ACTION().execute<App::Action::Selection::ExtendSelection>( 5.f );

	count = 0;
	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		const auto & selection = App::REG().get<App::System::Selection>( system );
		for ( auto it = selection.atoms.begin(); it != selection.atoms.end(); ++it )
		{
			count++;
		}
	}
	CHECK( count == 4171 );

	App::ACTION().execute<Clear>();

	range = { 1, static_cast<Index>( selection1.atoms.size() ) };
	App::ACTION().execute<SetSelected>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( range ) );
	App::ACTION().execute<SetVisible>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( range ), false );
	App::ACTION().execute<App::Action::Selection::ExtendSelection>( 4.f );

	count = 0;
	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		const auto & selection = App::REG().get<App::System::Selection>( system );
		for ( auto it = selection.atoms.begin(); it != selection.atoms.end(); ++it )
		{
			count++;
		}
	}
	CHECK( count == 0 );

	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		App::ACTION().execute<App::Action::Scene::DeleteSystem>( system );
	}

	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "test1.pdb" ) );
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "test2.pdb" ) );
	Entity system3	  = getSystemByFileName( "test1.pdb" );
	Entity system4	  = getSystemByFileName( "test2.pdb" );
	auto & selection3 = App::REG().get<App::System::Selection>( system3 );
	auto & visible3	  = App::REG().get<App::System::Visibility>( system3 );
	auto & selection4 = App::REG().get<App::System::Selection>( system4 );

	// Testing extendSelectionFromSelec 4.0 angstrom
	selection3.atoms.set( 0 );
	visible3.atoms.reset( 8 );
	App::ACTION().execute<App::Action::Selection::ExtendSelection>( 4.f );

	Util::Math::BitSet			  expected1 = Util::Math::BitSet( 10, false );
	Util::Math::BitSet			  expected2 = Util::Math::BitSet( 5, false );
	VTX::Util::Math::Range<Index> atomList { 0, 8 };
	expected1.set( atomList );
	atomList = { 0, 2 };
	expected2.set( atomList );

	CHECK( selection3.atoms == expected1 );
	CHECK( selection4.atoms == expected2 );

	// Testing extendSelectionFromSelec 5.0 angstrom
	atomList = { 1, 8 };
	selection3.atoms.reset( atomList );
	atomList = { 0, 2 };
	selection4.atoms.reset( atomList );
	expected2.set( 2 );
	App::ACTION().execute<App::Action::Selection::ExtendSelection>( 5.f );

	CHECK( selection3.atoms == expected1 );
	CHECK( selection4.atoms == expected2 );

	// Testing extendSelectionFromNonSelec
	selection3.atoms.reset( 4 );
	atomList = { 0, 5 };
	selection4.atoms.reset( atomList );
	atomList = { 3, 4 };
	expected2.set( atomList );
	App::ACTION().execute<App::Action::Selection::ExtendSelection>( 4.f );

	CHECK( selection3.atoms == expected1 );
	CHECK( selection4.atoms == expected2 );
}

TEST_CASE( "VTX_APP - Selection - Extend selection to residues", "[extendSelectionResidue][selection]" )
{
	using namespace VTX;
	App::Fixture app;
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "1AGA.mmtf" ) );
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "2qwo.pdb" ) );
	Entity system1 = getSystemByFileName( "1AGA.mmtf" );
	Entity system2 = getSystemByFileName( "2qwo.pdb" );

	Index toSelect { 118 };
	Index toMask { 119 };
	App::ACTION().execute<SetSelected>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toSelect ) );
	App::ACTION().execute<SetVisible>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ), false );

	toSelect = 1802;
	toMask	 = 1799;
	App::ACTION().execute<SetSelected>( system2, E_SYSTEM_ITEM::ATOM, IndexRangeList( toSelect ) );
	App::ACTION().execute<SetVisible>( system2, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ), false );

	App::ACTION().execute<App::Action::Selection::ExtendSelectionToResidue>();

	int count { 0 };
	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		const auto & selection = App::REG().get<App::System::Selection>( system );
		for ( auto it = selection.atoms.begin(); it != selection.atoms.end(); ++it )
		{
			count++;
		}
	}
	CHECK( count == 19 );

	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		App::ACTION().execute<App::Action::Scene::DeleteSystem>( system );
	}

	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "test1.pdb" ) );
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "test2.pdb" ) );
	Entity system3	  = getSystemByFileName( "test1.pdb" );
	Entity system4	  = getSystemByFileName( "test2.pdb" );
	auto & selection3 = App::REG().get<App::System::Selection>( system3 );
	auto & visible3	  = App::REG().get<App::System::Visibility>( system3 );
	auto & selection4 = App::REG().get<App::System::Selection>( system4 );

	Util::Math::BitSet			  expected1 = Util::Math::BitSet( 10, false );
	Util::Math::BitSet			  expected2 = Util::Math::BitSet( 5, false );
	VTX::Util::Math::Range<Index> atomList { 0, 4 };

	selection3.atoms.set( 0 );
	selection4.atoms.set( 0 );
	visible3.atoms.reset( 4 );
	expected1.set( atomList );
	atomList = { 0, 5 };
	expected2.set( atomList );

	App::ACTION().execute<App::Action::Selection::ExtendSelectionToResidue>();

	CHECK( selection3.atoms == expected1 );
	CHECK( selection4.atoms == expected2 );
}

TEST_CASE( "VTX_APP - Selection - RevertSelection", "[revertSelection][selection]" )
{
	using namespace VTX;
	App::Fixture app;
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "1AGA.mmtf" ) );
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "2qwo.pdb" ) );
	Entity		 system1	= getSystemByFileName( "1AGA.mmtf" );
	Entity		 system2	= getSystemByFileName( "2qwo.pdb" );
	const auto & selection1 = App::REG().get<App::System::Selection>( system1 );

	Core::Struct::IndexRange range { 1, static_cast<Index>( selection1.atoms.size() - 10 ) };
	App::ACTION().execute<SetSelected>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( range ) );

	Index toMask { 1 };
	App::ACTION().execute<SetVisible>( system2, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ), false );

	toMask = static_cast<Index>( selection1.atoms.size() - 1 );
	App::ACTION().execute<SetVisible>( system1, E_SYSTEM_ITEM::ATOM, IndexRangeList( toMask ), false );

	App::ACTION().execute<App::Action::Selection::InvertSelection>();

	int count { 0 };
	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		const auto & selection = App::REG().get<App::System::Selection>( system );
		for ( auto it = selection.atoms.begin(); it != selection.atoms.end(); ++it )
		{
			count++;
		}
	}
	CHECK( count == 4153 );

	for ( auto system : App::REG().view<Core::Struct::Topology>() )
	{
		App::ACTION().execute<App::Action::Scene::DeleteSystem>( system );
	}

	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "test1.pdb" ) );
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "test2.pdb" ) );
	Entity system3	  = getSystemByFileName( "test1.pdb" );
	Entity system4	  = getSystemByFileName( "test2.pdb" );
	auto & selection3 = App::REG().get<App::System::Selection>( system3 );
	auto & visible3	  = App::REG().get<App::System::Visibility>( system3 );
	auto & selection4 = App::REG().get<App::System::Selection>( system4 );
	auto & visible4	  = App::REG().get<App::System::Visibility>( system4 );

	Util::Math::BitSet			  expected1 = Util::Math::BitSet( 10, false );
	Util::Math::BitSet			  expected2 = Util::Math::BitSet( 5, false );
	VTX::Util::Math::Range<Index> atomList { 0, 5 };

	selection3.atoms.set( atomList );
	visible3.atoms.reset( 5 );
	atomList = { 6, 10 };
	expected1.set( atomList );
	atomList = { 1, 5 };
	visible4.atoms.reset( 0 );
	expected2.set( atomList );

	App::ACTION().execute<App::Action::Selection::InvertSelection>();

	CHECK( selection3.atoms == expected1 );
	CHECK( selection4.atoms == expected2 );
}

TEST_CASE( "VTX_APP - Selection - Loaded system starts empty", "[integration][selection]" )
{
	using namespace VTX;

	Fixture app;
	app.loadSystem();
	const auto [ ent, topology, selection ] = App::ECS::getFirstEntityWithComponents<Topology, System::Selection>();

	REQUIRE( topology.getChainCount() >= 1 );
	REQUIRE( topology.getResidueCount() >= 1 );
	REQUIRE( topology.getAtomCount() >= 1 );

	CHECK( selection.atoms.none() );
	CHECK( selection.atoms.count() == 0 );
	CHECK( getSelectionState( { ent, E_SYSTEM_ITEM::SYSTEM } ) == E_SELECTION_STATE::NONE );
	CHECK( getSelectionState( { ent, E_SYSTEM_ITEM::CHAIN, 0 } ) == E_SELECTION_STATE::NONE );
	CHECK( getSelectionState( { ent, E_SYSTEM_ITEM::RESIDUE, 0 } ) == E_SELECTION_STATE::NONE );
	CHECK( getSelectionState( { ent, E_SYSTEM_ITEM::ATOM, 0 } ) == E_SELECTION_STATE::NONE );
}

TEST_CASE( "VTX_APP - Selection - SetSelected maps items to atom selections", "[integration][selection]" )
{
	using namespace VTX;

	Fixture app;
	app.loadSystem();
	const auto [ system, topology, selection ] = App::ECS::getFirstEntityWithComponents<Topology, System::Selection>();

	SECTION( "atom overloads support replace / append / subtract" )
	{
		const auto residueIndexOpt = _findResidueWithMinimumAtomCount( topology, 2 );
		REQUIRE( residueIndexOpt.has_value() );

		const Index		 residueIndex = *residueIndexOpt;
		const IndexRange residueAtoms = topology.getResidueAtomRange( residueIndex );
		const Index		 firstAtom	  = residueAtoms.getFirst();
		const Index		 secondAtom	  = firstAtom + 1;

		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( firstAtom ) );

		CHECK( REG().get<System::Selection>( system ).atoms.count() == 1 );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::ATOM, firstAtom } ) == E_SELECTION_STATE::FULL );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::RESIDUE, residueIndex } ) == E_SELECTION_STATE::PARTIAL );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::SYSTEM } ) == E_SELECTION_STATE::PARTIAL );

		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( secondAtom ), true, true );

		const auto & updatedSelection = REG().get<System::Selection>( system );
		CHECK( updatedSelection.atoms.test( firstAtom ) );
		CHECK( updatedSelection.atoms.test( secondAtom ) );
		CHECK( updatedSelection.atoms.count() == 2 );

		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( firstAtom ), false, true );

		CHECK_FALSE( REG().get<System::Selection>( system ).atoms.test( firstAtom ) );
		CHECK( REG().get<System::Selection>( system ).atoms.test( secondAtom ) );
		CHECK( REG().get<System::Selection>( system ).atoms.count() == 1 );

		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( firstAtom ), true, true );
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( firstAtom ), false, false );

		CHECK_FALSE( REG().get<System::Selection>( system ).atoms.test( firstAtom ) );
		CHECK( REG().get<System::Selection>( system ).atoms.test( secondAtom ) );
		CHECK( REG().get<System::Selection>( system ).atoms.count() == 1 );
	}

	SECTION( "residue range overload expands residue indexes into atom ranges" )
	{
		REQUIRE( topology.getResidueCount() >= 3 );

		const IndexRange selectedResidues( 0, 2 );
		const IndexRange firstResidueAtoms	= topology.getResidueAtomRange( 0 );
		const IndexRange secondResidueAtoms = topology.getResidueAtomRange( 1 );
		const IndexRange thirdResidueAtoms	= topology.getResidueAtomRange( 2 );

		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::RESIDUE, IndexRangeList( selectedResidues ) );

		const auto & updatedSelection = REG().get<System::Selection>( system );
		_checkAtomRangeSelection( updatedSelection.atoms, firstResidueAtoms, true );
		_checkAtomRangeSelection( updatedSelection.atoms, secondResidueAtoms, true );
		_checkAtomRangeSelection( updatedSelection.atoms, thirdResidueAtoms, false );

		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::RESIDUE, 0 } ) == E_SELECTION_STATE::FULL );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::RESIDUE, 1 } ) == E_SELECTION_STATE::FULL );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::RESIDUE, 2 } ) == E_SELECTION_STATE::NONE );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::SYSTEM } ) == E_SELECTION_STATE::PARTIAL );

		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::RESIDUE, IndexRangeList( Index( 0 ) ), false, true );

		_checkAtomRangeSelection( REG().get<System::Selection>( system ).atoms, firstResidueAtoms, false );
		_checkAtomRangeSelection( REG().get<System::Selection>( system ).atoms, secondResidueAtoms, true );
	}

	SECTION( "system selection uses the default empty range list as full-system selection" )
	{
		const IndexRangeList noRanges;
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::SYSTEM, noRanges, true );

		CHECK( REG().get<System::Selection>( system ).atoms.count() == topology.getAtomCount() );
		CHECK( getSelectionState( { system, E_SYSTEM_ITEM::SYSTEM } ) == E_SELECTION_STATE::FULL );
	}
}

TEST_CASE( "VTX_APP - Selection - Clear handles this system / others / all systems", "[integration][selection]" )
{
	using namespace VTX;

	Fixture app;
	Entity	firstSystem	 = InvalidEntity;
	Entity	secondSystem = InvalidEntity;
	app.loadSystem();
	app.loadSystem();

	Registry & reg = App::REG();

	// Get the two loaded entities from view.
	{
		uint systemCount = 0;
		for ( const auto entity : reg.view<Topology>() )
		{
			if ( systemCount == 0 )
			{
				firstSystem = entity;
			}
			else if ( systemCount == 1 )
			{
				secondSystem = entity;
			}
			else
			{
				FAIL( "More than 2 systems loaded, test setup failure" );
			}
			systemCount++;
		}
		REQUIRE( systemCount == 2 );
		REQUIRE( firstSystem != InvalidEntity );
		REQUIRE( secondSystem != InvalidEntity );
	}

	ACTION().execute<SetSelected>( firstSystem, E_SYSTEM_ITEM::ATOM, IndexRangeList( Index( 0 ) ) );
	ACTION().execute<SetSelected>( secondSystem, E_SYSTEM_ITEM::ATOM, IndexRangeList( Index( 0 ) ) );

	CHECK( REG().get<System::Selection>( firstSystem ).atoms.count() == 1 );
	CHECK( REG().get<System::Selection>( secondSystem ).atoms.count() == 1 );

	ACTION().execute<Clear>( firstSystem, Clear::E_MODE::THIS );

	CHECK( REG().get<System::Selection>( firstSystem ).atoms.none() );
	CHECK( REG().get<System::Selection>( secondSystem ).atoms.count() == 1 );

	ACTION().execute<SetSelected>( firstSystem, E_SYSTEM_ITEM::ATOM, IndexRangeList( Index( 0 ) ) );
	ACTION().execute<Clear>( firstSystem, Clear::E_MODE::OTHERS );

	CHECK( REG().get<System::Selection>( firstSystem ).atoms.count() == 1 );
	CHECK( REG().get<System::Selection>( secondSystem ).atoms.none() );

	ACTION().execute<Clear>();

	CHECK( REG().get<System::Selection>( firstSystem ).atoms.none() );
	CHECK( REG().get<System::Selection>( secondSystem ).atoms.none() );
}

namespace
{
	/**
	 * @brief Get the atom in the middle of a molecule, so the test never relies on the first atom of a range.
	 */
	VTX::Index _middleAtom( const IndexRangeList & p_molecule )
	{
		// RangeList iterators have no iterator_traits: std::advance does not apply.
		auto it = p_molecule.begin();
		for ( size_t i = 0; i < p_molecule.count() / 2; ++i )
		{
			++it;
		}
		return *it;
	}

	VTX::Util::Math::BitSet _toBitSet(
		const size_t								p_atomCount,
		const std::vector<const IndexRangeList *> & p_molecules
	)
	{
		VTX::Util::Math::BitSet bitSet( p_atomCount, false );
		for ( const IndexRangeList * const molecule : p_molecules )
		{
			bitSet.set( *molecule );
		}
		return bitSet;
	}
} // namespace

TEST_CASE( "VTX_APP - Selection - Extend selection to molecules", "[extendSelectionMolecule][selection][molecule]" )
{
	using namespace VTX;
	App::Fixture app;
	app.loadSystem( VTX::FilePath( Util::Filesystem::getExecutableDir() / "data" / "1AGA.mmtf" ) );
	const Entity system = getSystemByFileName( "1AGA.mmtf" );

	const auto & topology  = App::REG().get<Topology>( system );
	const auto & selection = App::REG().get<App::System::Selection>( system );
	const auto & molecules = App::REG().get<Molecules>( system );
	const size_t atomCount = topology.getAtomCount();
	REQUIRE( not molecules.noBonds );
	REQUIRE( molecules.molecules.size() >= 2 );

	const IndexRangeList & moleculeA = molecules.molecules.front();
	const IndexRangeList & moleculeB = *std::next( molecules.molecules.begin() );
	REQUIRE( moleculeA.count() >= 3 );
	REQUIRE( not moleculeA.intersects( moleculeB ) );

	// Each SECTION reruns the test case from the top, on a freshly loaded system.
	SECTION( "One selected atom selects its whole molecule only" )
	{
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( _middleAtom( moleculeA ) ) );
		ACTION().execute<ExtendSelectionToMolecule>();

		CHECK( selection.atoms == _toBitSet( atomCount, { &moleculeA } ) );
	}

	SECTION( "Atoms in two molecules select both molecules" )
	{
		IndexRangeList atoms( _middleAtom( moleculeA ) );
		atoms.addValue( _middleAtom( moleculeB ) );
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, atoms );
		ACTION().execute<ExtendSelectionToMolecule>();

		CHECK( selection.atoms == _toBitSet( atomCount, { &moleculeA, &moleculeB } ) );
	}

	SECTION( "A fully selected molecule is left unchanged" )
	{
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, moleculeA );
		ACTION().execute<ExtendSelectionToMolecule>();

		CHECK( selection.atoms == _toBitSet( atomCount, { &moleculeA } ) );
	}

	SECTION( "Extending twice gives the same selection" )
	{
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( _middleAtom( moleculeB ) ) );
		ACTION().execute<ExtendSelectionToMolecule>();
		const VTX::Util::Math::BitSet once = selection.atoms;
		ACTION().execute<ExtendSelectionToMolecule>();

		CHECK( selection.atoms == once );
	}

	SECTION( "An empty selection stays empty" )
	{
		ACTION().execute<ExtendSelectionToMolecule>();

		CHECK( selection.atoms.none() );
	}

	SECTION( "Hidden atoms of the molecule are not selected" )
	{
		// Hide the first atom of molecule A, select another one of its atoms.
		const Index hiddenAtom	 = *moleculeA.begin();
		const Index selectedAtom = _middleAtom( moleculeA );
		REQUIRE( hiddenAtom != selectedAtom );

		ACTION().execute<SetVisible>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( hiddenAtom ), false );
		ACTION().execute<SetSelected>( system, E_SYSTEM_ITEM::ATOM, IndexRangeList( selectedAtom ) );
		ACTION().execute<ExtendSelectionToMolecule>();

		VTX::Util::Math::BitSet expected = _toBitSet( atomCount, { &moleculeA } );
		expected.reset( hiddenAtom );
		CHECK( selection.atoms == expected );
		CHECK_FALSE( selection.atoms.test( hiddenAtom ) );
	}
}
