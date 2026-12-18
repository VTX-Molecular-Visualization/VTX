#pragma once

#include <cstdint>
#include <string>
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
	 * @brief Shader parameter kinds.
	 */
	enum struct E_PARAMETER_KIND : uint8_t
	{
		UNIFORM_BUFFER,
		STORAGE_BUFFER,
		TEXTURE
	};

	/**
	 * @brief Uniform field.
	 */
	struct UniformField
	{
		std::string name;
		uint32_t	offset;
	};

	/**
	 * @brief Shader parameter.
	 */
	struct Parameter
	{
		std::string				  name;
		E_PARAMETER_KIND		  kind;
		uint32_t				  binding;
		std::vector<UniformField> fields;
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
	 * @brief Compiled program.
	 */
	struct CompiledProgram
	{
		std::vector<CompiledEntryPoint> entryPoints;
		std::vector<Parameter>			parameters;
	};
} // namespace VTX::Renderer::Shader
