#include <app/action/color.hpp>
#include <app/action/property.hpp>
#include <app/action/selection.hpp>
#include <app/fixture.hpp>
#include <app/helper/property.hpp>
#include <app/helper/system.hpp>
#include <app/services.hpp>
#include <app/system/color.hpp>
#include <algorithm>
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

	const System::PropertyColor propertyColor { "score", E_SYSTEM_ITEM::ATOM, System::E_GRADIENT::BATLOW };
	ACTION().execute<Action::Color::Add>( system, E_SYSTEM_ITEM::SYSTEM, propertyColor );

	REQUIRE( color.propertyColorAtoms.contains( propertyColor ) );
	CHECK( color.propertyColorAtoms.at( propertyColor ).count() == topology.getAtomCount() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } ) == System::E_COLOR_SCHEME::PROPERTY );
	CHECK( Helper::System::getPropertyColor( { system, E_SYSTEM_ITEM::SYSTEM } ) == propertyColor );

	for ( const auto & [ _, ranges ] : color.colorSchemeAtoms )
	{
		CHECK( ranges.isEmpty() );
	}

	const IndexRange residueAtoms = topology.getResidueAtomRange( 0 );
	ACTION().execute<Action::Color::Add>(
		system, E_SYSTEM_ITEM::RESIDUE, System::E_COLOR_SCHEME::ATOM, IndexRangeList( VTX::Index { 0 } )
	);

	CHECK( color.propertyColorAtoms.at( propertyColor ).count() == topology.getAtomCount() - residueAtoms.getCount() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::RESIDUE, 0 } ) == System::E_COLOR_SCHEME::ATOM );
	CHECK( not Helper::System::getPropertyColor( { system, E_SYSTEM_ITEM::RESIDUE, 0 } ).has_value() );

	ACTION().execute<Action::Color::Add>( system, E_SYSTEM_ITEM::SYSTEM, System::E_COLOR_SCHEME::ATOM );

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

	const std::optional<System::E_COLOR_SCHEME> scheme
		= Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } );

	ACTION().execute<Action::Selection::SelectAll>();
	ACTION().execute<Action::Color::AddSelected>(
		System::PropertyColor { "score", E_SYSTEM_ITEM::ATOM, System::E_GRADIENT::BATLOW }
	);

	CHECK( color.propertyColorAtoms.empty() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } ) == scheme );
}

TEST_CASE( "VTX_APP - Color - Gradient tables fill a palette page", "[unit][color]" )
{
	using namespace VTX;
	using namespace App;

	for ( size_t i = 0; i < System::GRADIENT_COUNT; ++i )
	{
		const auto colors = System::getGradientColors( static_cast<System::E_GRADIENT>( i ) );
		REQUIRE( colors.size() == Renderer::Color::PAGE_SIZE );
	}

	const auto gray = System::getGradientColors( System::E_GRADIENT::GRAY_C );
	CHECK( gray.front() == Util::Color::Rgba( 0.f, 0.f, 0.f ) );
	CHECK( gray.back() == Util::Color::Rgba( 1.f, 1.f, 1.f ) );
	for ( size_t i = 1; i < gray.size(); ++i )
	{
		CHECK( gray[ i ].r() >= gray[ i - 1 ].r() );
	}
}
