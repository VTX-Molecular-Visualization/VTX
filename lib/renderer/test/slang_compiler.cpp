#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <renderer/context/parameter_binding.hpp>
#include <renderer/graph_builder.hpp>
#include <renderer/shader/slang_compiler.hpp>
#include <set>
#include <string>
#include <util/exceptions.hpp>
#include <vector>

TEST_CASE( "SlangCompiler: every shader compiles to GLSL", "[renderer][shader]" )
{
	using namespace VTX::Renderer::Shader;

	const VTX::FilePath shadersDir = VTX_RENDERER_SHADERS_DIR;
	const SlangCompiler compiler( shadersDir );

	size_t count = 0;
	for ( const std::filesystem::directory_entry & entry : std::filesystem::recursive_directory_iterator( shadersDir ) )
	{
		if ( entry.path().extension() != ".slang" )
		{
			continue;
		}

		INFO( entry.path().string() );

		CompiledProgram program;
		REQUIRE_NOTHROW( program = compiler.compile( entry.path(), E_TARGET::GLSL ) );
		for ( const CompiledEntryPoint & entryPoint : program.entryPoints )
		{
			CHECK( not entryPoint.code.empty() );
		}

		std::set<uint32_t> bindings;
		for ( const Parameter & parameter : program.parameters )
		{
			INFO( parameter.name );
			CHECK( bindings.insert( parameter.binding ).second );
		}

		++count;
	}

	CHECK( count > 0 );
}

TEST_CASE( "SlangCompiler: selected entry points only expose the parameters they use", "[renderer][shader]" )
{
	using namespace VTX;
	using namespace VTX::Renderer::Shader;

	const SlangCompiler compiler( VTX_RENDERER_SHADERS_DIR );

	const auto compileSphere = [ & ]( const std::vector<std::string> & p_entryPoints )
	{ return compiler.compile( "sphere.slang", E_TARGET::GLSL, p_entryPoints ); };

	const auto parameterNames = []( const CompiledProgram & p_program )
	{
		std::set<std::string> names;
		for ( const Parameter & parameter : p_program.parameters )
		{
			names.insert( parameter.name );
		}
		return names;
	};

	SECTION( "Opaque" )
	{
		CompiledProgram program;
		REQUIRE_NOTHROW( program = compileSphere( { "vertexMain", "fragmentMain" } ) );

		REQUIRE( program.entryPoints.size() == 2 );
		CHECK( program.entryPoints[ 0 ].name == "vertexMain" );
		CHECK( program.entryPoints[ 0 ].stage == E_STAGE::VERTEX );
		CHECK( program.entryPoints[ 1 ].name == "fragmentMain" );
		CHECK( program.entryPoints[ 1 ].stage == E_STAGE::FRAGMENT );

		const std::set<std::string> names = parameterNames( program );
		CHECK( names.contains( "camera" ) );
		CHECK( names.contains( "indices" ) );
		CHECK_FALSE( names.contains( "depth" ) );
		CHECK_FALSE( names.contains( "frontDepth" ) );
		CHECK_FALSE( names.contains( "shading" ) );
	}

	SECTION( "Transparent front layer" )
	{
		CompiledProgram program;
		REQUIRE_NOTHROW( program = compileSphere( { "vertexTransparent", "fragmentFront" } ) );

		const std::set<std::string> names = parameterNames( program );
		CHECK( names.contains( "depth" ) );
		CHECK_FALSE( names.contains( "frontDepth" ) );
		CHECK_FALSE( names.contains( "shading" ) );
	}

	SECTION( "Transparent" )
	{
		CompiledProgram program;
		REQUIRE_NOTHROW( program = compileSphere( { "vertexTransparent", "fragmentTransparentDiffuse" } ) );

		const std::set<std::string> names = parameterNames( program );
		CHECK( names.contains( "depth" ) );
		CHECK( names.contains( "frontDepth" ) );
		CHECK( names.contains( "shading" ) );
		CHECK_FALSE( names.contains( "environment" ) );
		CHECK_FALSE( names.contains( "materialAlbedo" ) );
	}

	SECTION( "Transparent PBR" )
	{
		CompiledProgram program;
		REQUIRE_NOTHROW( program = compileSphere( { "vertexTransparent", "fragmentTransparentPBR" } ) );

		const std::set<std::string> names = parameterNames( program );
		CHECK( names.contains( "shading" ) );
		CHECK( names.contains( "environment" ) );
		CHECK( names.contains( "materialAlbedo" ) );
	}

	SECTION( "Unknown entry point" )
	{ REQUIRE_THROWS_AS( compileSphere( { "vertexMain", "unknown" } ), GraphicException ); }
}

TEST_CASE( "SlangCompiler: CPU uniform offsets match the reflected std140 layout", "[renderer][shader]" )
{
	using namespace VTX;
	using namespace VTX::Renderer;

	const FilePath directory = std::filesystem::temp_directory_path() / "vtx_renderer_test_uniforms";
	const FilePath path		 = directory / "uniforms.slang";
	std::filesystem::create_directories( directory );
	{
		std::ofstream file( path );
		file << R"(
struct Uniforms
{
	float  scalars[ 2 ];
	float  tail;
	float2 offset;
	uint   counts[ 3 ];
	float3 direction;
	float  intensity;
	float4 color;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "fragment" )]
float4 fragmentMain() : SV_Target0
{
	const float sum = uniforms.scalars[ 1 ] + uniforms.tail + uniforms.offset.y + float( uniforms.counts[ 2 ] )
					  + uniforms.direction.z + uniforms.intensity;
	return uniforms.color * sum;
}
)";
	}

	const Shader::SlangCompiler compiler( directory );
	Shader::CompiledProgram		compiled;
	REQUIRE_NOTHROW( compiled = compiler.compile( path, Shader::E_TARGET::GLSL ) );

	Desc::Program program;
	program.name	 = "Uniforms";
	program.uniforms = { makeUniformArray( "scalars", 0.f, 2 ),	   makeUniform( "tail", 0.f ),
						 makeUniform( "offset", Vec2f( 0.f ) ),	   makeUniformArray( "counts", 0u, 3 ),
						 makeUniform( "direction", Vec3f( 0.f ) ), makeUniform( "intensity", 0.f ),
						 makeUniform( "color", Vec4f( 0.f ) ) };

	CHECK_NOTHROW( Context::ParameterBinding::checkProgramUniforms( program, compiled.parameters ) );

	std::filesystem::remove_all( directory );
}
