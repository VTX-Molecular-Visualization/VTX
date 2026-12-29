#include <app/action/property.hpp>
#include <app/fixture.hpp>
#include <app/helper/property.hpp>
#include <app/helper/scene.hpp>
#include <catch2/catch_test_macros.hpp>
#include <io/json.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace
{
	std::vector<std::string> getNames(
		const std::vector<std::string_view> & p_paths,
		const std::vector<std::string> &	  p_requestedNames = {}
	)
	{
		std::vector<VTX::IO::Json::FieldPath> fieldPaths;
		for ( const std::string_view path : p_paths )
		{
			fieldPaths.push_back( VTX::IO::Json::parseFieldPath( path ) );
		}
		return VTX::App::Helper::Property::getNames( fieldPaths, p_requestedNames );
	}
} // namespace

TEST_CASE( "VTX_APP - Property - Names", "[property]" )
{
	using Names = std::vector<std::string>;

	CHECK( getNames( {} ).empty() );
	CHECK( getNames( { "/charges", "/scores" } ) == Names { "charges", "scores" } );
	CHECK( getNames( { "/a/charge", "/b/charge" } ) == Names { "charge", "charge_2" } );
	CHECK( getNames( { "/a/charge", "/b/charge", "/c/charge" } ) == Names { "charge", "charge_2", "charge_3" } );
	CHECK( getNames( { "/atoms/*/charge", "/charge" } ) == Names { "charge", "charge_2" } );
	CHECK( getNames( { "/charge_2", "/a/charge", "/b/charge" } ) == Names { "charge_2", "charge", "charge_3" } );
	CHECK( getNames( { "/a~1b" } ) == Names { "a/b" } );
	CHECK( getNames( { "", "" } ) == Names { "property", "property_2" } );
	CHECK( getNames( { "/charge", "/ charge " } ) == Names { "charge", "charge_2" } );
	CHECK( getNames( { "/ " } ) == Names { "property" } );

	CHECK( getNames( { "/a/charge", "/b/charge" }, { "x", "y" } ) == Names { "x", "y" } );
	CHECK( getNames( { "/a/charge", "/b/charge" }, { "x", "x" } ) == Names { "x", "x_2" } );
	CHECK( getNames( { "/a/charge", "/b/charge" }, { "", "charge" } ) == Names { "charge_2", "charge" } );
	CHECK( getNames( { "/a/charge", "/b/score" }, { " x ", "" } ) == Names { "x", "score" } );
	CHECK( getNames( { "/a/charge", "/b/charge" }, { " ", "" } ) == Names { "charge", "charge_2" } );
}

TEST_CASE( "VTX_APP - Property - Detect type", "[property]" )
{
	using VTX::Core::Struct::E_VALUE_TYPE;

	const VTX::IO::Json::Document document = VTX::IO::Json::Document::parse( R"({
		"integers": [ 1, 2 ],
		"bigIntegers": [ 1, 3000000000 ],
		"hugeIntegers": [ 1, 18446744073709551615 ],
		"floats": [ 1.5, 2 ],
		"bigFloats": [ 1.5, 1e100 ],
		"numericStrings": [ "1.5", "2" ],
		"labels": [ "a", "b" ],
		"booleans": [ true, false ],
		"nulls": [ 1, null ],
		"mixed": [ 1, "a" ]
	})" );

	const auto detect = [ &document ]( const std::string_view p_path )
	{ return VTX::App::Helper::Property::detectType( document, VTX::IO::Json::parseFieldPath( p_path ) ); };

	CHECK( detect( "/integers" ) == E_VALUE_TYPE::INT );
	CHECK( detect( "/bigIntegers" ) == E_VALUE_TYPE::INT );
	CHECK( detect( "/hugeIntegers" ) == E_VALUE_TYPE::DOUBLE );
	CHECK( detect( "/floats" ) == E_VALUE_TYPE::DOUBLE );
	CHECK( detect( "/bigFloats" ) == E_VALUE_TYPE::DOUBLE );
	CHECK( detect( "/numericStrings" ) == E_VALUE_TYPE::STRING );
	CHECK( detect( "/labels" ) == E_VALUE_TYPE::STRING );
	CHECK( not detect( "/booleans" ).has_value() );
	CHECK( not detect( "/nulls" ).has_value() );
	CHECK( not detect( "/mixed" ).has_value() );
}

TEST_CASE( "VTX_PYTHON_BINDING - atom property remap", "[property]" )
{
	using namespace VTX;
	App::Fixture app;
	app.loadSystem( std::string_view( "2qwo.pdb" ) );
	const Entity system	  = App::Helper::Scene::getSystemByFileName( "2qwo.pdb" );
	const auto & topology = App::REG().get<Core::Struct::Topology>( system );
	REQUIRE( topology.atomIndexesFromOriginal.has_value() );

	size_t nonIdentity = 0;
	for ( Index o = 0; o < topology.atomIndexesFromOriginal->size(); ++o )
	{
		nonIdentity += ( *topology.atomIndexesFromOriginal )[ o ] != o;
	}

	std::vector<int64_t> values( topology.getAtomCount() );
	for ( size_t o = 0; o < values.size(); ++o )
	{
		values[ o ] = static_cast<int64_t>( o ); // value = original index
	}
	App::Action::Property::Set().execute( system, "orig", Core::Struct::E_SYSTEM_ITEM::ATOM, values );

	const auto & stored
		= std::get<std::vector<int64_t>>( App::REG().get<Core::Struct::Property>( system ).atoms.at( "orig" ) );
	size_t misplaced = 0;
	for ( Index i = 0; i < topology.getAtomCount(); ++i )
	{
		misplaced += stored[ i ] != static_cast<int64_t>( topology.getAtomOriginalIndex( i ).value_or( i ) );
	}
	WARN(
		"atoms=" << topology.getAtomCount() << " nonIdentityMappings=" << nonIdentity
				 << " misplacedValues=" << misplaced
	);
	CHECK( misplaced == 0 );
}