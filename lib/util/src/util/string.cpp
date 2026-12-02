#include "util/string.hpp"
#include "util/fmt/duration.hpp"
#include "util/fmt/mem_size.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <fmt/format.h>
#include <iomanip>
#include <sstream>

namespace VTX::Util::String
{

	std::string floatToStr( const float p_value, const int p_nbDecimals )
	{
		std::stringstream strStream;
		strStream << std::fixed << std::setprecision( p_nbDecimals ) << p_value;
		return strStream.str();
	}

	std::string toUpper( const std::string & p_str )
	{
		std::string result = p_str;

		std::ranges::transform(
			result,
			result.begin(),
			[]( const unsigned char p_char ) { return static_cast<char>( std::toupper( p_char ) ); }
		);

		return result;
	}

	std::string toLower( const std::string & p_str )
	{
		std::string result = p_str;

		std::ranges::transform(
			result,
			result.begin(),
			[]( const unsigned char p_char ) { return static_cast<char>( std::tolower( p_char ) ); }
		);

		return result;
	}

	bool equalsIgnoreCase( const std::string_view p_lhs, const std::string_view p_rhs ) noexcept
	{
		return std::ranges::equal(
			p_lhs,
			p_rhs,
			[]( const unsigned char p_left, const unsigned char p_right )
			{ return std::tolower( p_left ) == std::tolower( p_right ); }
		);
	}

	std::string memSizeToStr( const size_t p_size, const bool p_isBase10 )
	{ return fmt::format( "{}", FormattedMemSize { p_size, p_isBase10 } ); }

	std::string durationToStr( const float p_durationInMs )
	{ return fmt::format( "{}", FormattedDuration { p_durationInMs } ); }

	std::string generateUniqueName(
		const std::string_view							p_name,
		const std::function<bool( std::string_view )> & p_exists
	)
	{
		if ( not p_exists( p_name ) )
		{
			return std::string( p_name );
		}

		size_t digitsStart = p_name.size();
		while ( digitsStart > 0 && std::isdigit( static_cast<unsigned char>( p_name[ digitsStart - 1 ] ) ) )
		{
			--digitsStart;
		}

		std::string_view base	 = p_name;
		uint			 counter = 2;
		uint			 value	 = 0;
		if ( digitsStart > 1 && digitsStart < p_name.size() && p_name[ digitsStart - 1 ] == '_'
			 && std::from_chars( p_name.data() + digitsStart, p_name.data() + p_name.size(), value ).ec == std::errc {} )
		{
			base	= p_name.substr( 0, digitsStart - 1 );
			counter = value + 1;
		}

		std::string name;
		do
		{
			name = fmt::format( "{}_{}", base, counter++ );
		} while ( p_exists( name ) );

		return name;
	}

} // namespace VTX::Util::String
