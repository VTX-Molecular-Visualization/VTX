#pragma once

#include "renderer/shader/compiled_program.hpp"
#include <cstdint>
#include <memory>
#include <util/filesystem.hpp>
#include <variant>
#include <vector>

namespace VTX::Renderer::Shader
{

	/**
	 * @brief Shader target languages.
	 */
	enum struct E_TARGET : uint8_t
	{
		GLSL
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
		CompiledProgram compile( const FilePath & p_path, const E_TARGET p_target ) const;

		static bool isSlang( const std::variant<FilePath, std::vector<FilePath>> & p_shaders );

	  private:
		/**
		 * @brief pImpl.
		 */
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
} // namespace VTX::Renderer::Shader
