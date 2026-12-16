#pragma once

#include <string>
#include <vector>

namespace VTX::Util::Memory
{
	template<typename T>
	[[nodiscard]] constexpr size_t dynamicMemoryUsage( const std::vector<T> & p_vector ) noexcept
	{ return p_vector.capacity() * sizeof( T ); }

	[[nodiscard]] inline size_t dynamicMemoryUsage( const std::vector<std::string> & p_vector ) noexcept
	{
		const size_t ssoCapacity = std::string().capacity();

		size_t out = p_vector.capacity() * sizeof( std::string );
		for ( const std::string & s : p_vector )
		{
			if ( s.capacity() > ssoCapacity )
			{
				out += s.capacity() + 1;
			}
		}
		return out;
	}
} // namespace VTX::Util::Memory
