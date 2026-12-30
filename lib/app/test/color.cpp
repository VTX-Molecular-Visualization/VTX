#include <algorithm>
#include <app/action/color.hpp>
#include <app/action/property.hpp>
#include <app/action/selection.hpp>
#include <app/fixture.hpp>
#include <app/helper/property.hpp>
#include <app/helper/source.hpp>
#include <app/helper/system.hpp>
#include <app/pass/pass_manager.hpp>
#include <app/pass/system_updater.hpp>
#include <app/preset/color_layout.hpp>
#include <app/services.hpp>
#include <app/system/color.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <core/struct/molecule.hpp>
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <memory>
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
		system, "label", E_SYSTEM_ITEM::ATOM, PropertyValues( std::vector<std::string>( topology.getAtomCount(), "a" ) )
	);

	const std::vector<std::string> numericNames = Helper::Property::getNumericNames( system, E_SYSTEM_ITEM::ATOM );
	CHECK( numericNames == std::vector<std::string> { "score" } );

	const System::PropertyColor propertyColor { "score", E_SYSTEM_ITEM::ATOM, Util::Color::E_GRADIENT::BATLOW };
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
		system, "score", E_SYSTEM_ITEM::ATOM, PropertyValues( std::vector<std::string>( topology.getAtomCount(), "a" ) )
	);

	CHECK( Helper::Property::hasProperty( system, E_SYSTEM_ITEM::ATOM, "score" ) );
	CHECK( not Helper::Property::isNumericProperty( system, E_SYSTEM_ITEM::ATOM, "score" ) );

	const std::optional<System::E_COLOR_SCHEME> scheme
		= Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } );

	ACTION().execute<Action::Selection::SelectAll>();
	ACTION().execute<Action::Color::AddSelected>( System::PropertyColor {
		"score", E_SYSTEM_ITEM::ATOM, Util::Color::E_GRADIENT::BATLOW } );

	CHECK( color.propertyColorAtoms.empty() );
	CHECK( Helper::System::countAssignedColorAtoms( color ) == topology.getAtomCount() );
	CHECK( Helper::System::getColorScheme( { system, E_SYSTEM_ITEM::SYSTEM } ) == scheme );
}

namespace
{
	/**
	 * @brief Replaces the app's SystemUpdater pass by one owned by the test, so the test can call the renderer
	 * source interface (fillAtomColors) directly. Restores the app pass on destruction.
	 */
	class ScopedSystemUpdater
	{
	  public:
		ScopedSystemUpdater()
		{
			VTX::App::PASS().tryRemovePass<VTX::App::Pass::SystemUpdater>();
			_updater = std::make_unique<VTX::App::Pass::SystemUpdater>();
		}

		~ScopedSystemUpdater()
		{
			_updater.reset();
			VTX::App::PASS().addPass<VTX::App::Pass::SystemUpdater>();
		}

		// Per-atom palette indices, as uploaded to the GPU.
		std::vector<VTX::Renderer::PaletteIndex> atomColors( const VTX::Entity p_system ) const
		{
			const auto & topology = VTX::App::REG().get<VTX::Core::Struct::Topology>( p_system );
			std::vector<VTX::Renderer::PaletteIndex> colors( topology.getAtomCount() );
			_updater->fillAtomColors( VTX::App::Helper::Source::toKey( p_system ), colors );
			return colors;
		}

	  private:
		std::unique_ptr<VTX::App::Pass::SystemUpdater> _updater;
	};

	// Mirrors the gradient mapping of the property color pass: value rank in [min, max] -> gradient page entry.
	VTX::Renderer::PaletteIndex expectedGradientColor(
		const VTX::Util::Color::E_GRADIENT p_gradient,
		const double					   p_value,
		const double					   p_min,
		const double					   p_max
	)
	{
		const double t	   = p_max > p_min ? ( p_value - p_min ) / ( p_max - p_min ) : 0.5;
		const size_t entry = static_cast<size_t>( std::round( t * double( VTX::App::Preset::COLOR_LAYOUT_SIZE - 1 ) ) );
		return static_cast<VTX::Renderer::PaletteIndex>(
			( 1 + static_cast<size_t>( p_gradient ) ) * VTX::Renderer::Color::PAGE_SIZE + entry
		);
	}
} // namespace

TEST_CASE( "VTX_APP - Color - Property color is rendered per scope", "[integration][color][property][molecule]" )
{
	/**
	 * @brief Colors a system by a numeric property, then reads the per-atom palette the renderer receives.
	 * Every atom must get the gradient entry of the value of the item (residue or molecule) it belongs to.
	 */
	using namespace VTX;
	using namespace Core::Struct;
	using namespace App;

	Fixture app;
	app.loadSystem();
	const auto [ system, topology, color ] = App::ECS::getFirstEntityWithComponents<Topology, System::Color>();
	const Molecules & molecules			   = REG().get<Molecules>( system );
	REQUIRE( PASS().hasPass<Pass::SystemUpdater>() );
	REQUIRE( not molecules.noBonds );
	REQUIRE( molecules.molecules.size() >= 2 );

	constexpr Util::Color::E_GRADIENT gradient = Util::Color::E_GRADIENT::BATLOW;
	const Renderer::PaletteIndex	  unknown
		= static_cast<Renderer::PaletteIndex>( Preset::E_LAYOUT_COLOR_INDEX::ATOM_UNKNOWN );

	// Checks every atom of each item against the gradient entry of that item's value.
	const auto checkItems = [ & ](
								const std::vector<Renderer::PaletteIndex> & p_colors,
								const std::vector<IndexRangeList> &			p_itemAtoms,
								const std::vector<double> &					p_values
							)
	{
		const auto [ minIt, maxIt ] = std::minmax_element( p_values.begin(), p_values.end() );
		size_t unknownAtoms = 0, wrongAtoms = 0;
		for ( size_t item = 0; item < p_itemAtoms.size(); ++item )
		{
			const Renderer::PaletteIndex expected = expectedGradientColor( gradient, p_values[ item ], *minIt, *maxIt );
			for ( const Index atom : p_itemAtoms[ item ] )
			{
				unknownAtoms += p_colors[ atom ] == unknown;
				wrongAtoms += p_colors[ atom ] != unknown && p_colors[ atom ] != expected;
			}
		}
		INFO( "Atoms colored unknown: " << unknownAtoms << ", atoms with a wrong gradient entry: " << wrongAtoms );
		CHECK( unknownAtoms == 0 );
		CHECK( wrongAtoms == 0 );
	};

	ScopedSystemUpdater updater;

	SECTION( "Residue scope (control: existing path)" )
	{
		std::vector<double>			residueValues( topology.getResidueCount() );
		std::vector<IndexRangeList> residueAtoms( topology.getResidueCount() );
		for ( Index residue = 0; residue < topology.getResidueCount(); ++residue )
		{
			residueValues[ residue ] = static_cast<double>( residue );
			residueAtoms[ residue ]	 = IndexRangeList { topology.getResidueAtomRange( residue ) };
		}
		ACTION().execute<Action::Property::Set>( system, "value", E_SYSTEM_ITEM::RESIDUE, residueValues );
		ACTION().execute<Action::Color::Add>(
			system, E_SYSTEM_ITEM::SYSTEM, System::PropertyColor { "value", E_SYSTEM_ITEM::RESIDUE, gradient }
		);

		checkItems( updater.atomColors( system ), residueAtoms, residueValues );
	}

	// One distinct value per molecule: molecule i -> i.
	std::vector<double> moleculeValues( molecules.molecules.size() );
	for ( size_t molecule = 0; molecule < moleculeValues.size(); ++molecule )
	{
		moleculeValues[ molecule ] = static_cast<double>( molecule );
	}

	SECTION( "Molecule scope, no atom property with the same name" )
	{
		// Bug: the pass looks the name up in the atom properties, finds nothing, and leaves every atom unknown.
		ACTION().execute<Action::Property::Set>( system, "value", E_SYSTEM_ITEM::MOLECULE, moleculeValues );
		ACTION().execute<Action::Color::Add>(
			system, E_SYSTEM_ITEM::SYSTEM, System::PropertyColor { "value", E_SYSTEM_ITEM::MOLECULE, gradient }
		);

		checkItems( updater.atomColors( system ), molecules.molecules, moleculeValues );
	}

	SECTION( "Molecule scope, shadowed by an atom property with the same name" )
	{
		// Bug: the pass reads the atom property instead (here: atom index), so colors vary inside each molecule.
		std::vector<double> atomValues( topology.getAtomCount() );
		for ( Index atom = 0; atom < topology.getAtomCount(); ++atom )
		{
			atomValues[ atom ] = static_cast<double>( topology.getAtomCount() - atom );
		}
		ACTION().execute<Action::Property::Set>( system, "value", E_SYSTEM_ITEM::ATOM, atomValues );
		ACTION().execute<Action::Property::Set>( system, "value", E_SYSTEM_ITEM::MOLECULE, moleculeValues );
		ACTION().execute<Action::Color::Add>(
			system, E_SYSTEM_ITEM::SYSTEM, System::PropertyColor { "value", E_SYSTEM_ITEM::MOLECULE, gradient }
		);

		checkItems( updater.atomColors( system ), molecules.molecules, moleculeValues );
	}
}
