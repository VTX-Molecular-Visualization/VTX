#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <renderer/shader/slang_compiler.hpp>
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

		std::vector<CompiledEntryPoint> entryPoints;
		REQUIRE_NOTHROW( entryPoints = compiler.compile( entry.path(), E_TARGET::GLSL ) );
		for ( const CompiledEntryPoint & entryPoint : entryPoints )
		{
			CHECK( not entryPoint.code.empty() );
		}

		++count;
	}

	CHECK( count > 0 );
}
