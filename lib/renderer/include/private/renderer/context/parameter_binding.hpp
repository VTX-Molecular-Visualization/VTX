#pragma once

#include "renderer/descriptors.hpp"
#include "renderer/shader/compiled_program.hpp"
#include <optional>
#include <vector>

namespace VTX::Renderer::Context::ParameterBinding
{
	/**
	 * @brief Resource bound to a shader parameter.
	 */
	struct ResolvedParameter
	{
		Shader::E_PARAMETER_KIND kind;
		Desc::Key				 resource;
		std::optional<Desc::Key> sampler;
		Desc::Binding			 binding;
	};

	/**
	 * @brief Resolve the resource bound to each shader parameter of a program.
	 */
	std::vector<ResolvedParameter> resolveProgramParameters(
		const Desc::Pass &					   p_pass,
		const Desc::Program &				   p_program,
		const Desc::Resources &				   p_resources,
		const std::vector<Shader::Parameter> & p_parameters
	);

	/**
	 * @brief Find a buffer in a pass by parameter name.
	 */
	std::optional<Desc::Buffer> programUniformBuffer( const Desc::Program & p_program );

	/**
	 * @brief Check that all program uniforms are bound to a resource in the pass.
	 */
	void checkProgramUniforms( const Desc::Program & p_program, const std::vector<Shader::Parameter> & p_parameters );
} // namespace VTX::Renderer::Context::ParameterBinding
