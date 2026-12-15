#pragma once

#include "renderer/descriptors.hpp"
#include "renderer/shader/compiled_program.hpp"
#include <optional>
#include <string>
#include <vector>

namespace VTX::Renderer::Context::ParameterBinding
{
	/**
	 * @brief Find a resource binding in a pass by type and parameter name.
	 */
	const Desc::ResourceBinding * findBinding(
		const std::vector<Desc::ResourceBinding> & p_bindings,
		const Desc::E_RESOURCE_TYPE				   p_type,
		const std::string &						   p_parameter
	);

	/**
	 * @brief Find a buffer key in a pass by parameter name.
	 */
	std::optional<Desc::Key> findBufferKey(
		const Desc::Pass &		p_pass,
		const Desc::Program &	p_program,
		const Desc::Resources & p_resources,
		const std::string &		p_parameter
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
