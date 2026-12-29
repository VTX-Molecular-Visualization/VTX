#include "app/services.hpp"
#include "util/filesystem.hpp"
#include "util/logger.hpp"
#include <app/action/io.hpp>
#include <app/action/property.hpp>
#include <app/action/scene.hpp>
#include <app/fixture.hpp>
#include <app/python_binding/interpretor.hpp>
#include <app/vtx_app.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <core/struct/molecule.hpp>
#include <core/struct/property.hpp>
#include <future>
#include <python_binding/interpretor.hpp>
#include <source_location>
#include <sstream>
#include <util/math/range_list.hpp>

namespace Test
{
	void loadSystem( const char * p_filename )
	{
		using namespace VTX;
		const FilePath					 systemPath = VTX::Util::Filesystem::getExecutableDir() / "data" / p_filename;
		VTX::App::Action::IO::LoadSystem openAction;
		openAction.execute( systemPath );
	}

	std::string string( std::source_location p_ )
	{ return fmt::format( "file : <{}> at line <{}>", p_.file_name(), p_.line() ); }

	VTX::App::Arguments pythonArguments()
	{
		VTX::App::Arguments args = VTX::App::Fixture::getDefaultArguments();
		args.noPython			 = false;
		return args;
	}
} // namespace Test

using AsyncJobResult = VTX::App::PythonBinding::Interpretor::AsyncJobResult;

TEST_CASE( "VTX_PYTHON_BINDING - VTX API Selection return types - random", "[app][python][integration][types][random]" )
{
	/**
	 * @brief The intend of this test is to diagnose a bug that occurs randomly in release mode.
	 */
	/*
	using namespace VTX;
	using SelectionUtil				   = App::Test::Util::Selection;
	const uint32_t NUMBER_OF_ITERATION = 20;
	App::Fixture   app( Test::pythonArguments() );

	Test::loadSystem( "1AGA.mmtf" );
	for ( uint32_t it_idx = 0; it_idx < NUMBER_OF_ITERATION; it_idx++ )
	{
		std::shared_ptr<std::promise<AsyncJobResult>>		 promise = std::make_shared<std::promise<AsyncJobResult>>();
		VTX::App::PythonBinding::Interpretor::AsyncJobResult rslt;
		try
		{
			VTX::App::INTERPRETOR().runCommand( "select(system_names='1AGA').getAtoms()", promise );
		}
		catch ( const CommandException & e )
		{
			VTX_ERROR( "Command exception raised in python command and catched in the UT : {}", e.what() );
			CHECK( false );
		}
		catch ( const std::exception & e )
		{
			VTX_ERROR( "Anonymous exception raised in python command and catched in the UT : {}", e.what() );
			CHECK( false );
		}
		catch ( ... )
		{
			VTX_ERROR(
				"Unknown exception raised in python command and catched in the UT at {}",
				Test::string( std::source_location() )
			);
			CHECK( false );
		}
		try
		{
			auto _future = promise->get_future();
			_future.wait(); // Necessary on ubunutu for some reason
			if ( _future.valid() )
				rslt = _future.get();
		}
		catch ( const std::exception & e )
		{
			VTX_ERROR( "Anonymous exception raised in the future get in the UT : {}", e.what() );
			CHECK( false );
		}
		CHECK( rslt.resultStr.find( "CollectionAtom" ) != rslt.resultStr.npos );
	}
	*/
}

TEST_CASE( "VTX_PYTHON_BINDING - VTX API Selection return types", "[app][python][integration][types]" )
{
	/**
	 * @brief We check that the python return types of the select return object are those expected (those from the
	 * PythonBinding::API)
	 */

	/*
	using namespace VTX;
	using namespace VTX::App;
	using SelectionUtil = App::Test::Util::Selection;
	App::Fixture app( Test::pythonArguments() );

	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  _future = promise->get_future();
	::Test::loadSystem( "1AGA.mmtf" );
	try
	{
		INTERPRETOR().runCommand( "select(system_names='1AGA').getAtoms()", promise );
		VTX::App::PythonBinding::Interpretor::AsyncJobResult rslt;
		if ( _future.valid() )
			rslt = _future.get();
		CHECK( rslt.resultStr.find( "CollectionAtom" ) != rslt.resultStr.npos );
	}
	catch ( const CommandException & e )
	{
		VTX_ERROR( "Command exception raised in python command and catched in the UT : {}", e.what() );
		CHECK( false );
	}
	catch ( ... )
	{
		VTX_ERROR(
			"Unknown exception raised in python command and catched in the UT at {}",
			::Test::string( std::source_location() )
		);
		CHECK( false );
	}
	promise = std::make_shared<std::promise<AsyncJobResult>>();
	_future = promise->get_future();
	try
	{
		INTERPRETOR().runCommand( "select(system_names='1AGA').getResidues()", promise );
		VTX::App::PythonBinding::Interpretor::AsyncJobResult rslt;
		_future.wait();
		if ( _future.valid() )
			rslt = _future.get();
		CHECK( rslt.resultStr.find( "CollectionResidue" ) != rslt.resultStr.npos );
	}
	catch ( const CommandException & e )
	{
		VTX_ERROR( "Command exception raised in python command and catched in the UT : {}", e.what() );
		CHECK( false );
	}
	catch ( ... )
	{
		VTX_ERROR(
			"Unknown exception raised in python command and catched in the UT at {}",
			::Test::string( std::source_location() )
		);
		CHECK( false );
	}
	promise = std::make_shared<std::promise<AsyncJobResult>>();
	_future = promise->get_future();
	try
	{
		INTERPRETOR().runCommand( "select(system_names='1AGA').getChains()", promise );
		VTX::App::PythonBinding::Interpretor::AsyncJobResult rslt;
		_future.wait();
		if ( _future.valid() )
			rslt = _future.get();
		CHECK( rslt.resultStr.find( "CollectionChain" ) != rslt.resultStr.npos );
	}
	catch ( const CommandException & e )
	{
		VTX_ERROR( "Command exception raised in python command and catched in the UT : {}", e.what() );
		CHECK( false );
	}
	catch ( ... )
	{
		VTX_ERROR(
			"Unknown exception raised in python command and catched in the UT at {}",
			::Test::string( std::source_location() )
		);
		CHECK( false );
	}
	promise = std::make_shared<std::promise<AsyncJobResult>>();
	_future = promise->get_future();
	try
	{
		INTERPRETOR().runCommand( "select(system_names='1AGA').getSystems()", promise );
		VTX::App::PythonBinding::Interpretor::AsyncJobResult rslt;
		_future.wait();
		if ( _future.valid() )
			rslt = _future.get();
		CHECK( rslt.resultStr.find( "CollectionSystem" ) != rslt.resultStr.npos );
	}
	catch ( const CommandException & e )
	{
		VTX_ERROR( "Command exception raised in python command and catched in the UT : {}", e.what() );
		CHECK( false );
	}
	catch ( ... )
	{
		VTX_ERROR(
			"Unknown exception raised in python command and catched in the UT at {}",
			::Test::string( std::source_location() )
		);
		CHECK( false );
	}
	*/
}

TEST_CASE( "VTX_PYTHON_BINDING - VTX API Collection crash", "[app][python][integration][collection]" )
{
	/**
	 * @brief We test collection behavior
	 */
	/*
	using namespace VTX;
	using namespace VTX::App;
	using SelectionUtil = App::Test::Util::Selection;
	App::Fixture app( Test::pythonArguments() );

	::Test::loadSystem( "1AGA.mmtf" );
	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  _future = promise->get_future();

	try
	{
		INTERPRETOR().runCommand( "len(select(system_names='1AGA').getAtoms())", promise );
		VTX::App::PythonBinding::Interpretor::AsyncJobResult rslt;
		_future.wait();
		if ( _future.valid() )
			rslt = _future.get();
		CHECK( rslt.resultStr == "126" );
	}
	catch ( ... )
	{
		CHECK( false );
	}
	{
		promise = std::make_shared<std::promise<AsyncJobResult>>();
		_future = promise->get_future();
		INTERPRETOR().runCommand( "select(system_names='1AGA').getAtoms()[100]", promise );
		_future.wait();
	}
	CHECK( _future.get().success == true );
	{
		promise = std::make_shared<std::promise<AsyncJobResult>>();
		_future = promise->get_future();
		INTERPRETOR().runCommand( "select(system_names='1AGA').getAtoms()[1000]", promise );
		_future.wait();
	}
	REQUIRE( _future.valid() );
	CHECK( _future.get().success == false );*/
}

TEST_CASE( "VTX_PYTHON_BINDING - VTX API Selection Tests", "[app][python][integration][selection]" ) {
	/**
	 * @brief We Check that the selection work as intended
	 */
	/*
	using namespace VTX;
	using namespace VTX::App;
	using SelectionUtil = App::Test::Util::Selection;
	App::Fixture app( Test::pythonArguments() );

	::Test::loadSystem( "1AGA.mmtf" );
	::Test::loadSystem( "4HHB.pdb" );
	::Test::loadSystem( "8QHQ.pdb" );

	App::Component::Chemistry::System & mol4hhb
		= App::SCENE().getComponentByName<App::Component::Chemistry::System>( "4HHB" );

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_1",
			"select( system_names='4HHB' )",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB" ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_indexes_1",
			"select( system_indexes=0 )",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "1AGA" ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_chain_names_1",
			"select( system_names='4HHB', chain_names='A' )",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", { 0 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_chain_indexes_1",
			"select( system_names='4HHB', chain_indexes=1 )",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", { 1 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_chain_names_1",
			"select( chain_names='A' )",
			SelectionUtil::createSelection(
				{ *SelectionUtil::generateSystemData( "4HHB", { 0 } ),
				  *SelectionUtil::generateSystemData( "1AGA", { 0 } ),
				  *SelectionUtil::generateSystemData( "8QHQ", { 0 } ) }
			)
		)
	);

	std::unique_ptr<App::Selection::SelectionData> allHistidineOn4HHB = SelectionUtil::generateSystemData(
		"4HHB",
		{},
		{
			20 - 1,
			45 - 1,
			50 - 1,
			58 - 1,
			72 - 1,
			87 - 1,
			89 - 1,
			103 - 1,
			112 - 1,
			122 - 1,
			141 + 2 - 1,
			141 + 63 - 1,
			141 + 77 - 1,
			141 + 92 - 1,
			141 + 97 - 1,
			141 + 116 - 1,
			141 + 117 - 1,
			141 + 143 - 1,
			141 + 146 - 1,
			141 + 146 + 20 - 1,
			141 + 146 + 45 - 1,
			141 + 146 + 50 - 1,
			141 + 146 + 58 - 1,
			141 + 146 + 72 - 1,
			141 + 146 + 87 - 1,
			141 + 146 + 89 - 1,
			141 + 146 + 103 - 1,
			141 + 146 + 112 - 1,
			141 + 146 + 122 - 1,
			141 + 146 + 141 + 2 - 1,
			141 + 146 + 141 + 63 - 1,
			141 + 146 + 141 + 77 - 1,
			141 + 146 + 141 + 92 - 1,
			141 + 146 + 141 + 97 - 1,
			141 + 146 + 141 + 116 - 1,
			141 + 146 + 141 + 117 - 1,
			141 + 146 + 141 + 143 - 1,
			141 + 146 + 141 + 146 - 1,
		}
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_residue_names_1",
			"select( system_names='4HHB', residue_names='HIS' )",
			SelectionUtil::createSelection( allHistidineOn4HHB )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_residue_names_1",
			"select( system_names='4HHB', residue_names='H' )",
			SelectionUtil::createSelection( allHistidineOn4HHB )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_residue_names_1",
			"select( system_names='4HHB', residue_names='Histidine' )",
			SelectionUtil::createSelection( allHistidineOn4HHB )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_system_names_chain_res_1",
			"select( system_names='4HHB', chain_names='B', residue_indexes=4 )",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", {}, { 144 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_mol_chain_res_atom_1",
			"select( system_names='4HHB', chain_names='A', residue_indexes=10, atom_types='C')",
			SelectionUtil::createSelection(
				SelectionUtil::generateSystemData( "4HHB", {}, {}, { 66, 67, 69, 70, 71 } )
			)
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_mol_chain_res_atom_2",
			"select( system_names='4HHB', chain_names='A', residue_indexes=10, atom_names='C')",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", {}, {}, { 67 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_addition_1",
			"select( system_names='4HHB', chain_names='A' ) + select( system_names='4HHB', chain_names='C')",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", { 0, 2 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_substract_1",
			"select(system_names='4HHB', chain_names='A' ) - select( system_names='4HHB', chain_names='B')",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", { 0 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_intersect_1",
			"intersect(select( system_names='4HHB' ), select( chain_names='A' ))",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB", { 0 } ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_intersect_1",
			"intersect(select( system_names='4HHB' ), select( residue_names='HIS' ))",
			SelectionUtil::createSelection( allHistidineOn4HHB )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_exclusive_1",
			"exclusive( (select( system_names='4HHB' ) - select(  system_names='4HHB', residue_names='HIS' )), "
			"select( system_names='4HHB', "
			"residue_names='HIS' "
			") )",
			SelectionUtil::createSelection( SelectionUtil::generateSystemData( "4HHB" ) )
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_empty_1", "select( system_names='Nimportequoi', chain_indexes=1 )", App::Selection::Selection()
		)
	);

	CHECK(
		SelectionUtil::checkSelection(
			"test_empty_2",
			"select( system_names='4HHB', residue_names='his' )",
			SelectionUtil::createSelection( allHistidineOn4HHB )
		)
	);
	*/
};

TEST_CASE( "VTX_PYTHON_BINDING - Script execution via interpretor", "[python][binding][script][method]" )
{
	/**
	 * @brief We make sure calling with an existing method works but calling a non-existing one doesn't
	 */
	using namespace VTX;
	using namespace VTX::App;
	App::Fixture app( Test::pythonArguments() );

	const FilePath internalDataDir = Util::Filesystem::getExecutableDir() / "data";
	const FilePath scriptPath	   = internalDataDir / "script_test.py";

	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  future  = promise->get_future();
	App::INTERPRETOR().runScript( scriptPath, promise );
	REQUIRE( app.runUntilReady( future, App::Fixture::SCRIPT_TIMEOUT ) );
	CHECK( future.get().success == true );
	const FilePath badScriptPath = internalDataDir / "bad_script_test.py";

	promise										= std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult> badScriptFuture = promise->get_future();
	App::INTERPRETOR().runScript( badScriptPath, promise );
	REQUIRE( app.runUntilReady( badScriptFuture, App::Fixture::SCRIPT_TIMEOUT ) );
	CHECK( badScriptFuture.get().success == false );
}

TEST_CASE( "VTX_PYTHON_BINDING - Python binding smoke test", "[python][binding][smoke]" )
{
	using namespace VTX;
	using namespace VTX::App;
	App::Fixture app( Test::pythonArguments() );

	const FilePath internalDataDir = Util::Filesystem::getExecutableDir() / "data";
	const FilePath scriptPath	   = internalDataDir / "python_binding_smoke.py";

	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  future  = promise->get_future();
	App::INTERPRETOR().runScript( scriptPath, promise );

	REQUIRE( app.runUntilReady( future, App::Fixture::SCRIPT_TIMEOUT ) );
	const AsyncJobResult result = future.get();
	INFO( result.resultStr );
	CHECK( result.success == true );
}

TEST_CASE( "VTX_PYTHON_BINDING - Python trajectory binding smoke test", "[python][binding][smoke][trajectory]" )
{
	using namespace VTX;
	using namespace VTX::App;
	App::Fixture app( Test::pythonArguments() );
	app.loadSystem( std::string_view( "1gcn.pdb" ) );

	const FilePath internalDataDir = Util::Filesystem::getExecutableDir() / "data";
	const FilePath scriptPath	   = internalDataDir / "python_binding_trajectory_smoke.py";

	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  future  = promise->get_future();
	App::INTERPRETOR().runScript( scriptPath, promise );

	REQUIRE( app.runUntilReady( future, App::Fixture::SCRIPT_TIMEOUT ) );
	const AsyncJobResult result = future.get();
	INFO( result.resultStr );
	CHECK( result.success == true );
}

TEST_CASE( "VTX_PYTHON_BINDING - Molecule properties", "[python][binding][property][molecule]" )
{
	/**
	 * @brief We make sure properties on molecule can be red an written back and forth between python and c++
	 */

	using namespace VTX;
	using namespace VTX::App;
	using Core::Struct::E_SYSTEM_ITEM;

	App::Fixture app( Test::pythonArguments() );
	app.loadSystem( std::string_view( "2qwo.pdb" ) );

	const auto systems = REG().view<Core::Struct::Topology, Core::Struct::Molecules>();
	REQUIRE( std::distance( systems.begin(), systems.end() ) == 1 );
	const Entity					system	  = *systems.begin();
	const Core::Struct::Molecules & molecules = REG().get<Core::Struct::Molecules>( system );
	const Core::Struct::Topology &	topology  = REG().get<Core::Struct::Topology>( system );
	REQUIRE( not molecules.noBonds );
	REQUIRE( molecules.molecules.size() >= 2 );

	// Seed one property of each value type at molecule scope, plus one residue property to check isolation.
	const size_t			 moleculeCount = molecules.molecules.size();
	std::vector<double>		 charges( moleculeCount );
	std::vector<int64_t>	 counts( moleculeCount );
	std::vector<std::string> labels( moleculeCount );
	for ( size_t i = 0; i < moleculeCount; ++i )
	{
		charges[ i ] = static_cast<double>( i ) * 0.5;
		counts[ i ]	 = static_cast<int64_t>( i ) * 10;
		labels[ i ]	 = fmt::format( "m{}", i );
	}
	Action::Property::Set().execute( system, "charge", E_SYSTEM_ITEM::MOLECULE, charges );
	Action::Property::Set().execute( system, "count", E_SYSTEM_ITEM::MOLECULE, counts );
	Action::Property::Set().execute( system, "label", E_SYSTEM_ITEM::MOLECULE, labels );
	Action::Property::Set().execute(
		system, "residueScore", E_SYSTEM_ITEM::RESIDUE, std::vector<double>( topology.getOriginalResidueCount(), 1.0 )
	);

	const FilePath scriptPath = Util::Filesystem::getExecutableDir() / "data" / "python_binding_molecule_properties.py";
	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  future  = promise->get_future();
	App::INTERPRETOR().runScript( scriptPath, promise );

	REQUIRE( app.runUntilReady( future, App::Fixture::SCRIPT_TIMEOUT ) );
	const AsyncJobResult result = future.get();
	INFO( result.resultStr );
	REQUIRE( result.success == true );

	// The edits made from Python must land in the molecule storage, at the right index only.
	const Core::Struct::Property & property = REG().get<Core::Struct::Property>( system );
	REQUIRE( property.molecules.contains( "charge" ) );
	REQUIRE( property.molecules.contains( "count" ) );
	REQUIRE( property.molecules.contains( "label" ) );
	CHECK( property.molecules.size() == 3 );
	CHECK( property.atoms.empty() );
	CHECK( property.residues.size() == 1 );

	const auto & storedCharges = std::get<std::vector<double>>( property.molecules.at( "charge" ) );
	const auto & storedCounts  = std::get<std::vector<int64_t>>( property.molecules.at( "count" ) );
	const auto & storedLabels  = std::get<std::vector<std::string>>( property.molecules.at( "label" ) );
	REQUIRE( storedCharges.size() == moleculeCount );
	CHECK( storedCharges[ 0 ] == 0.0 );
	CHECK( storedCharges[ 1 ] == 2.0 );
	CHECK( storedCounts[ 1 ] == 3 );
	CHECK( storedLabels[ 1 ] == "edited" );
	for ( size_t i = 2; i < moleculeCount; ++i )
	{
		CHECK( storedCharges[ i ] == charges[ i ] );
		CHECK( storedCounts[ i ] == counts[ i ] );
		CHECK( storedLabels[ i ] == labels[ i ] );
	}
}

namespace Test
{
	AsyncJobResult runDataScript( VTX::App::Fixture & p_app, const char * p_scriptName )
	{
		const VTX::FilePath scriptPath = VTX::Util::Filesystem::getExecutableDir() / "data" / p_scriptName;
		std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
		std::future<AsyncJobResult>					  future  = promise->get_future();
		VTX::App::INTERPRETOR().runScript( scriptPath, promise );

		REQUIRE( p_app.runUntilReady( future, VTX::App::Fixture::SCRIPT_TIMEOUT ) );
		return future.get();
	}
} // namespace Test

TEST_CASE( "VTX_PYTHON_BINDING - Molecule API without bonds", "[python][binding][molecule][consistency]" )
{
	/**
	 * @brief Without bonds, the Python API exposes one molecule per atom (molecule index == atom index).
	 * Every molecule action must then act on that atom, like getAtoms() reports.
	 */
	using namespace VTX;
	using namespace VTX::App;

	App::Fixture app( Test::pythonArguments() );
	app.loadSystem( std::string_view( "no_bonds_ions.pdb" ) );

	const auto systems = REG().view<Core::Struct::Topology, Core::Struct::Molecules>();
	REQUIRE( std::distance( systems.begin(), systems.end() ) == 1 );
	const Entity system = *systems.begin();
	REQUIRE( REG().get<Core::Struct::Topology>( system ).getAtomCount() == 3 );
	REQUIRE( REG().get<Core::Struct::Molecules>( system ).noBonds );

	const AsyncJobResult result = Test::runDataScript( app, "python_binding_molecule_no_bonds.py" );
	INFO( result.resultStr );
	CHECK( result.success == true );
}

TEST_CASE( "VTX_PYTHON_BINDING - Molecule API with lone atoms", "[python][binding][molecule][consistency]" )
{
	/**
	 * @brief In a bonded system, lone atoms (e.g. oxygen-only waters) are bonded to nothing.
	 * They are not stored as molecules to save memory, so getMolecule() on them raises IndexError,
	 * while atoms of a molecule resolve to the molecule that holds them.
	 */
	using namespace VTX;
	using namespace VTX::App;

	App::Fixture app( Test::pythonArguments() );
	app.loadSystem( std::string_view( "2qwo.pdb" ) );

	const auto systems = REG().view<Core::Struct::Topology, Core::Struct::Molecules>();
	REQUIRE( std::distance( systems.begin(), systems.end() ) == 1 );
	const Entity					system	  = *systems.begin();
	const Core::Struct::Molecules & molecules = REG().get<Core::Struct::Molecules>( system );
	const Core::Struct::Topology &	topology  = REG().get<Core::Struct::Topology>( system );
	REQUIRE( not molecules.noBonds );
	REQUIRE( topology.bondPairAtomIndexes.size() >= 2 );

	// Sanity on the data: 2qwo does hold atoms that no molecule contains.
	size_t moleculeAtomCount = 0;
	for ( const Core::Struct::IndexRangeList & it_molecule : molecules.molecules )
	{
		moleculeAtomCount += it_molecule.count();
	}
	INFO( "Atoms: " << topology.getAtomCount() << ", atoms in molecules: " << moleculeAtomCount );
	REQUIRE( moleculeAtomCount < topology.getAtomCount() );

	const AsyncJobResult result = Test::runDataScript( app, "python_binding_molecule_lone_atoms.py" );
	INFO( result.resultStr );
	CHECK( result.success == true );
}

TEST_CASE( "VTX_PYTHON_BINDING - Simple command execution", "[python][nothing]" )
{
	/**
	 * @brief We test one of the most basic python (i.e. assigning an int to a named var) command to make sure
	 * it works
	 */
	using namespace VTX;
	using namespace VTX::App;
	const App::Fixture							  app( Test::pythonArguments() );
	std::shared_ptr<std::promise<AsyncJobResult>> promise = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  future  = promise->get_future();
	App::INTERPRETOR().runCommand( "s = 1", promise );
	CHECK( future.get().success == true );
}

TEST_CASE( "VTX_PYTHON_BINDING - Script execution via command", "[python][binding][command][script]" )
{
	/**
	 * @brief We ensure the runScript command works with a good path, and doesn't work with a path that point toward a
	 * non-existing element.
	 */
	using namespace VTX;
	using namespace VTX::App;
	const App::Fixture app( Test::pythonArguments() );

	const FilePath internalDataDir = Util::Filesystem::getExecutableDir() / "data";
	const FilePath scriptPath	   = internalDataDir / "script_test.py";

	std::shared_ptr<std::promise<AsyncJobResult>> promise	   = std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult>					  future	   = promise->get_future();
	std::stringstream							  ssCommandRun = std::stringstream();
	ssCommandRun << "vtx.runScript(" << scriptPath << " )";
	App::INTERPRETOR().runCommand( ssCommandRun.str(), promise );
	CHECK( future.get().success == true );

	promise										= std::make_shared<std::promise<AsyncJobResult>>();
	std::future<AsyncJobResult> badScriptFuture = promise->get_future();
	App::INTERPRETOR().runCommand( "vtx.runScript('bzzzz')", promise );
	CHECK( badScriptFuture.get().success == false );
}