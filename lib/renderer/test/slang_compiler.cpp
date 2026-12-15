#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <renderer/shader/slang_compiler.hpp>
#include <set>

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
