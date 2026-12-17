#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <util/string.hpp>
#include <vector>

TEST_CASE( "Util::String edge cases", "[unit]" )
{
	using namespace VTX::Util::String;
	CHECK( trim( " \talpha \n" ) == "alpha" );
	CHECK( trim( " \t" ).empty() );
	CHECK( trimStart( "  alpha " ) == "alpha " );
	CHECK( trimEnd( " alpha  " ) == " alpha" );
	CHECK( ( split( "a,,b,", ',' ) == std::vector<std::string> { "a", "", "b", "" } ) );
	CHECK( replaceFirst( "aaa", "a", "b" ) == "baa" );
	CHECK( replaceAll( "aaaa", "aa", "b" ) == "bb" );
	CHECK( replaceAll( "aa", "a", "aa" ) == "aaaa" );
	CHECK( replaceAll( "aaa", "a", "a" ) == "aaa" );
	CHECK( replaceAll( "aaa", "a", "" ).empty() );
	CHECK( replaceAll( "abc", "", "x" ) == "abc" );
}

// string.hpp
TEST_CASE( "Util::String", "[unit]" )
{
	std::string str = "   test   ";
	str				= VTX::Util::String::trimStart( str );
	CHECK( str == "test   " );

	str = "   test   ";
	str = VTX::Util::String::trimEnd( str );
	CHECK( str == "   test" );

	str = "   test   ";
	str = VTX::Util::String::trim( str );
	CHECK( str == "test" );

	str = "a string with characters to replace";
	str = VTX::Util::String::replaceAll( str, "r", "t" );
	CHECK( str == "a stting with chatactets to teplace" );
	const std::string strToReplace = "a string";
	CHECK( VTX::Util::String::replaceAll( strToReplace, "r", "t" ) == "a stting" );

	CHECK( VTX::Util::String::replaceFirst( "a[token]z", "[token]", "id" ) == "aidz" );
	CHECK( VTX::Util::String::replaceFirst( "[token][token]", "[token]", "id" ) == "id[token]" );
	CHECK( VTX::Util::String::replaceFirst( "abc", "b", "long" ) == "alongc" );
	CHECK( VTX::Util::String::replaceFirst( "abc", "b", "" ) == "ac" );
	CHECK( VTX::Util::String::replaceFirst( "abc", "missing", "id" ) == "abc" );

	const float f = 3.14159;
	CHECK( VTX::Util::String::floatToStr( f, 0 ) == "3" );
	CHECK( VTX::Util::String::floatToStr( f, 2 ) == "3.14" );
	CHECK( VTX::Util::String::floatToStr( f, 5 ) == "3.14159" );

	CHECK( VTX::Util::String::strToNumber<VTX::uint>( "3" ) == 3u );
	CHECK( VTX::Util::String::strToNumber<int>( "-3" ) == -3 );
	CHECK_THROWS_AS( VTX::Util::String::strToNumber<VTX::uint>( "3.14159" ), std::invalid_argument );
	CHECK_THROWS_AS( VTX::Util::String::strToNumber<VTX::uint>( "" ), std::invalid_argument );
	CHECK_THROWS_AS( VTX::Util::String::strToNumber<VTX::uint>( "-1" ), std::invalid_argument );
	CHECK_THROWS_AS(
		VTX::Util::String::strToNumber<VTX::uint>( std::to_string( std::numeric_limits<VTX::uint>::max() ) + "0" ),
		std::invalid_argument );

	str = "123 abcDefghijklmnopqrstuvwxyZ.()+";
	str = VTX::Util::String::toUpper( str );
	CHECK( str == "123 ABCDEFGHIJKLMNOPQRSTUVWXYZ.()+" );
}

TEST_CASE( "Util::String::generateUniqueName", "[unit]" )
{
	const std::vector<std::string> taken { "name", "name_2", "other_5", "digits2" };
	const auto					   exists = [ &taken ]( const std::string_view p_name )
	{ return std::ranges::find( taken, p_name ) != taken.end(); };

	CHECK( VTX::Util::String::generateUniqueName( "free", exists ) == "free" );
	CHECK( VTX::Util::String::generateUniqueName( "name", exists ) == "name_3" );
	CHECK( VTX::Util::String::generateUniqueName( "name_2", exists ) == "name_3" );
	CHECK( VTX::Util::String::generateUniqueName( "other_5", exists ) == "other_6" );
	CHECK( VTX::Util::String::generateUniqueName( "digits2", exists ) == "digits2_2" );
}
