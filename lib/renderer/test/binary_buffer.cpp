#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include <renderer/binary_buffer.hpp>
#include <renderer/graph_builder.hpp>
#include <util/types.hpp>

namespace
{
	using namespace VTX;
	using namespace VTX::Renderer;

	template<typename T>
	T readAt( const SpanBytes p_bytes, const size_t p_offset )
	{
		T value {};
		std::memcpy( &value, p_bytes.data() + p_offset, sizeof( T ) );
		return value;
	}
} // namespace

TEST_CASE( "BinaryBuffer: std140 scalar array uses a 16-byte stride", "[renderer][binary_buffer]" )
{
	BinaryBuffer140 buffer;
	CHECK( buffer.write( makeUniformArray( "scalars", 1.f, 2 ) ) == 0 );
	CHECK( buffer.write( makeUniform( "tail", 2.f ) ) == 32 );
	buffer.close();

	const SpanBytes bytes = buffer.bytes();
	REQUIRE( bytes.size() == 48 );
	CHECK( readAt<float>( bytes, 0 ) == 1.f );
	CHECK( readAt<float>( bytes, 4 ) == 0.f );
	CHECK( readAt<float>( bytes, 16 ) == 1.f );
	CHECK( readAt<float>( bytes, 32 ) == 2.f );
}

TEST_CASE( "BinaryBuffer: std430 scalar array is tightly packed", "[renderer][binary_buffer]" )
{
	BinaryBuffer430 buffer;
	CHECK( buffer.write( makeUniformArray( "scalars", 1.f, 2 ) ) == 0 );
	CHECK( buffer.write( makeUniform( "tail", 2.f ) ) == 8 );
	buffer.close();

	const SpanBytes bytes = buffer.bytes();
	REQUIRE( bytes.size() == 16 );
	CHECK( readAt<float>( bytes, 4 ) == 1.f );
	CHECK( readAt<float>( bytes, 8 ) == 2.f );
}

TEST_CASE( "BinaryBuffer: std140 array starts on a 16-byte boundary", "[renderer][binary_buffer]" )
{
	BinaryBuffer140 buffer;
	CHECK( buffer.write( makeUniform( "first", 1.f ) ) == 0 );
	CHECK( buffer.write( makeUniformArray( "offsets", Vec2f( 1.f, 2.f ), 2 ) ) == 16 );
	CHECK( buffer.write( makeUniform( "tail", 3.f ) ) == 48 );
	buffer.close();

	const SpanBytes bytes = buffer.bytes();
	CHECK( readAt<float>( bytes, 36 ) == 2.f );
}

TEST_CASE( "BinaryBuffer: std430 vec3 array uses a 16-byte stride", "[renderer][binary_buffer]" )
{
	BinaryBuffer430 buffer;
	CHECK( buffer.write( makeUniformArray( "directions", Vec3f( 1.f, 2.f, 3.f ), 2 ) ) == 0 );
	CHECK( buffer.write( makeUniform( "tail", 4.f ) ) == 32 );
	buffer.close();

	const SpanBytes bytes = buffer.bytes();
	CHECK( readAt<float>( bytes, 16 ) == 1.f );
	CHECK( readAt<float>( bytes, 12 ) == 0.f );
}

TEST_CASE( "BinaryBuffer: std140 scalar fills the padding after a vec3", "[renderer][binary_buffer]" )
{
	BinaryBuffer140 buffer;
	CHECK( buffer.write( makeUniform( "direction", Vec3f( 1.f, 2.f, 3.f ) ) ) == 0 );
	CHECK( buffer.write( makeUniform( "intensity", 4.f ) ) == 12 );
	CHECK( buffer.write( makeUniform( "color", Vec4f( 1.f ) ) ) == 16 );
	buffer.close();

	const SpanBytes bytes = buffer.bytes();
	REQUIRE( bytes.size() == 32 );
	CHECK( readAt<float>( bytes, 8 ) == 3.f );
	CHECK( readAt<float>( bytes, 12 ) == 4.f );
}

TEST_CASE( "BinaryBuffer: std140 vec3 array keeps a 16-byte stride", "[renderer][binary_buffer]" )
{
	BinaryBuffer140 buffer;
	CHECK( buffer.write( makeUniformArray( "directions", Vec3f( 1.f, 2.f, 3.f ), 2 ) ) == 0 );
	CHECK( buffer.write( makeUniform( "tail", 4.f ) ) == 32 );
}

TEST_CASE( "BinaryBuffer: vec4 array and plain values keep their layout", "[renderer][binary_buffer]" )
{
	BinaryBuffer140 buffer;
	CHECK( buffer.write( makeUniformArray( "colors", Vec4f( 1.f ), 2 ) ) == 0 );
	CHECK( buffer.write( makeUniform( "scale", 1.f ) ) == 32 );
	CHECK( buffer.write( makeUniform( "offset", Vec2f( 1.f ) ) ) == 40 );
	CHECK( buffer.write( makeUniform( "color", Vec4f( 1.f ) ) ) == 48 );
}

TEST_CASE( "BinaryBuffer: pack() picks std140 for uniform buffers and std430 otherwise", "[renderer][binary_buffer]" )
{
	Desc::Buffer buffer;
	buffer.values = { makeUniformArray( "scalars", 1.f, 2 ), makeUniform( "tail", 2.f ) };

	buffer.usage = Desc::E_BUFFER_USAGE::UNIFORM;
	CHECK( pack( buffer ).size() == 48 );

	buffer.usage = Desc::E_BUFFER_USAGE::STORAGE;
	CHECK( pack( buffer ).size() == 16 );
}
