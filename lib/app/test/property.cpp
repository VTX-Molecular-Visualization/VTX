#include <app/helper/property.hpp>
#include <catch2/catch_test_macros.hpp>
#include <string>
#include <string_view>
#include <util/json.hpp>
#include <vector>

namespace
{
	std::vector<std::string> getNames(
		const std::vector<std::string_view> & p_paths,
		const std::vector<std::string> &	  p_requestedNames = {}
	)
	{
		std::vector<VTX::Util::Json::FieldPath> fieldPaths;
		for ( const std::string_view path : p_paths )
		{
			fieldPaths.push_back( VTX::Util::Json::parseFieldPath( path ) );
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

	const VTX::Util::Json::Document document = VTX::Util::Json::Document::parse( R"({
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
	{ return VTX::App::Helper::Property::detectType( document, VTX::Util::Json::parseFieldPath( p_path ) ); };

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
