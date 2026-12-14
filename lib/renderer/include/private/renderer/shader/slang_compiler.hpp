#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <util/filesystem.hpp>
#include <vector>

namespace VTX::Renderer::Shader
{

	/**
	 * @brief Shader stages.
	 */
	enum struct E_STAGE : uint8_t
	{
		VERTEX,
		FRAGMENT,
		COMPUTE
	};

	/**
	 * @brief Shader target languages.
	 */
	enum struct E_TARGET : uint8_t
	{
		GLSL
	};

	/**
	 * @brief Compiled entry point.
	 */
	struct CompiledEntryPoint
	{
		std::string name;
		E_STAGE		stage;
		std::string code;
	};

	/**
	 * @brief Wrapper around the Slang to compile .slang source code to others.
	 */
	class SlangCompiler
	{
	  public:
		/**
		 * @brief Constructors.
		 */
		explicit SlangCompiler( const FilePath & p_searchPath );
		~SlangCompiler();
		SlangCompiler( const SlangCompiler & )			   = delete;
		SlangCompiler & operator=( const SlangCompiler & ) = delete;

		/**
		 * @brief Compile a .slang file to the given target language.
		 */
		std::vector<CompiledEntryPoint> compile( const FilePath & p_path, const E_TARGET p_target ) const;

	  private:
		/**
		 * @brief pImpl.
		 */
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
} // namespace VTX::Renderer::Shader
