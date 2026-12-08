#include <app/action/color.hpp>
#include <app/action/property.hpp>
#include <app/action/selection.hpp>
#include <app/fixture.hpp>
#include <app/helper/property.hpp>
#include <app/helper/system.hpp>
#include <app/services.hpp>
#include <app/system/color.hpp>
#include <catch2/catch_test_macros.hpp>
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <optional>
#include <renderer/color.hpp>
#include <string>
#include <util/action_manager.hpp>
#include <vector>

TEST_CASE( "VTX_APP - Color - Property color scheme is exclusive", "[integration][color]" )
{
	using namespace VTX;
	using namespace Core::Struct;
	using namespace App;

	Fixture app;
	app.loadSystem();
	const auto [ system, topology, color ] = App::ECS::getFirstEntityWithComponents<Topology, System::Color>();

	ACTION().execute<Action::Property::Set>(
		system, "score", E_SYSTEM_ITEM::ATOM, PropertyValues( std::vector<double>( topology.getAtomCount(), 1. ) )
	);
	ACTION().execute<Action::Property::Set>(
		system,
		"label",
		E_SYSTEM_ITEM::ATOM,
		PropertyValues( std::vector<std::string>( topology.getAtomCount(), "a" ) )
	);

	const std::vector<std::string> numericNames = Helper::Property::getNumericNames( system, E_SYSTEM_ITEM::ATOM );
	CHECK( numericNames == std::vector<std::string> { "score" } );

	const Renderer::Color::PropertyColor propertyColor { "score", E_SYSTEM_ITEM::ATOM, Renderer::E_GRADIENT::BATLOW };
	ACTION().execute<Action::Color::Add>( system, E_SYSTEM_ITEM::SYSTEM, propertyColor );

	REQUIRE( color.propertyColorAtoms.contains( propertyColor ) );
	CHECK( color.propertyColorAtoms.at( propertyColor ).count() == topology.getAtomCount() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } ) == Renderer::E_COLOR_SCHEME::PROPERTY );
	CHECK( Helper::System::getPropertyColor( { system, E_SYSTEM_ITEM::SYSTEM } ) == propertyColor );

	for ( const auto & [ _, ranges ] : color.colorSchemeAtoms )
	{
		CHECK( ranges.isEmpty() );
	}

	const IndexRange residueAtoms = topology.getResidueAtomRange( 0 );
	ACTION().execute<Action::Color::Add>(
		system, E_SYSTEM_ITEM::RESIDUE, Renderer::E_COLOR_SCHEME::ATOM, IndexRangeList( VTX::Index { 0 } )
	);

	CHECK( color.propertyColorAtoms.at( propertyColor ).count() == topology.getAtomCount() - residueAtoms.getCount() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::RESIDUE, 0 } ) == Renderer::E_COLOR_SCHEME::ATOM );
	CHECK( not Helper::System::getPropertyColor( { system, E_SYSTEM_ITEM::RESIDUE, 0 } ).has_value() );

	ACTION().execute<Action::Color::Add>( system, E_SYSTEM_ITEM::SYSTEM, Renderer::E_COLOR_SCHEME::ATOM );

	CHECK( color.propertyColorAtoms.empty() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
}

TEST_CASE( "VTX_APP - Color - Selection ignores non-numeric properties", "[integration][color]" )
{
	using namespace VTX;
	using namespace Core::Struct;
	using namespace App;

	Fixture app;
	app.loadSystem();
	const auto [ system, topology, color ] = App::ECS::getFirstEntityWithComponents<Topology, System::Color>();

	ACTION().execute<Action::Property::Set>(
		system,
		"score",
		E_SYSTEM_ITEM::ATOM,
		PropertyValues( std::vector<std::string>( topology.getAtomCount(), "a" ) )
	);

	CHECK( Helper::Property::hasProperty( system, E_SYSTEM_ITEM::ATOM, "score" ) );
	CHECK( not Helper::Property::isNumericProperty( system, E_SYSTEM_ITEM::ATOM, "score" ) );

	const std::optional<Renderer::E_COLOR_SCHEME> scheme
		= Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } );

	ACTION().execute<Action::Selection::SelectAll>();
	ACTION().execute<Action::Color::AddSelected>(
		Renderer::Color::PropertyColor { "score", E_SYSTEM_ITEM::ATOM, Renderer::E_GRADIENT::BATLOW }
	);

	CHECK( color.propertyColorAtoms.empty() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } ) == scheme );
}
