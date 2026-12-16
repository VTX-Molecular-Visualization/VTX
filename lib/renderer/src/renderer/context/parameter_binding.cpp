#include "renderer/context/parameter_binding.hpp"
#include "renderer/binary_buffer.hpp"
#include <algorithm>
#include <cassert>
#include <string>
#include <util/enum.hpp>
#include <util/exceptions.hpp>

namespace VTX::Renderer::Context::ParameterBinding
{
	namespace
	{
		std::optional<Desc::Key> findGeometryBufferKey(
			const Desc::Program &	p_program,
			const Desc::Resources & p_resources,
			const std::string &		p_parameter
		)
		{
			using namespace Desc;

			if ( not p_program.drawCall.has_value() )
			{
				return std::nullopt;
			}

			const auto itGeometry = p_resources.geometries.find( p_program.drawCall->geometry );
			if ( itGeometry == p_resources.geometries.end() )
			{
				return std::nullopt;
			}
			const Geometry & geometry = itGeometry->second;

			for ( const std::optional<Key> & key : { geometry.indiceBuffer, geometry.indirectBuffer } )
			{
				if ( not key )
				{
					continue;
				}

				const auto itBuffer = p_resources.buffers.find( *key );
				if ( itBuffer != p_resources.buffers.end() && itBuffer->second.parameter == p_parameter )
				{
					return key;
				}
			}

			return std::nullopt;
		}

		const Desc::ResourceBinding * findBinding(
			const std::vector<Desc::ResourceBinding> & p_bindings,
			const Desc::E_RESOURCE_TYPE				   p_type,
			const std::string &						   p_parameter
		)
		{
			const auto it = std::ranges::find_if(
				p_bindings,
				[ & ]( const Desc::ResourceBinding & p_binding )
				{ return p_binding.type == p_type && p_binding.parameter == p_parameter; }
			);

			return it == p_bindings.end() ? nullptr : &*it;
		}

		std::optional<Desc::Key> findBufferKey(
			const Desc::Pass &		p_pass,
			const Desc::Program &	p_program,
			const Desc::Resources & p_resources,
			const std::string &		p_parameter
		)
		{
			using namespace Desc;

			if ( p_parameter == PROGRAM_UNIFORMS_PARAMETER )
			{
				return p_program.uniforms.empty() ? std::nullopt : std::optional<Key> { p_program.name };
			}

			for ( const std::vector<ResourceBinding> * const bindings : { &p_pass.inputs, &p_pass.outputs } )
			{
				const ResourceBinding * const binding = findBinding( *bindings, E_RESOURCE_TYPE::BUFFER, p_parameter );
				if ( binding != nullptr )
				{
					return binding->primary;
				}
			}

			const std::optional<Key> geometryKey = findGeometryBufferKey( p_program, p_resources, p_parameter );
			if ( geometryKey )
			{
				return geometryKey;
			}

			constexpr E_BUFFER_USAGE geometryUsage = E_BUFFER_USAGE::INDEX | E_BUFFER_USAGE::INDIRECT;

			std::optional<Key> bufferKey;
			for ( const auto & [ key, buffer ] : p_resources.buffers )
			{
				if ( buffer.parameter != p_parameter || Util::Enum::hasAnyBit( buffer.usage, geometryUsage ) )
				{
					continue;
				}

				if ( bufferKey )
				{
					throw GraphicException(
						"Parameter '{}' matches several buffers: '{}' and '{}'", p_parameter, *bufferKey, key
					);
				}

				bufferKey = key;
			}

			return bufferKey;
		}
	} // namespace

	std::vector<ResolvedParameter> resolveProgramParameters(
		const Desc::Pass &					   p_pass,
		const Desc::Program &				   p_program,
		const Desc::Resources &				   p_resources,
		const std::vector<Shader::Parameter> & p_parameters
	)
	{
		using namespace Desc;

		std::vector<ResolvedParameter> resolved;
		resolved.reserve( p_parameters.size() );

		for ( const Shader::Parameter & parameter : p_parameters )
		{
			if ( parameter.kind == Shader::E_PARAMETER_KIND::TEXTURE )
			{
				const ResourceBinding * const input
					= findBinding( p_pass.inputs, E_RESOURCE_TYPE::TEXTURE, parameter.name );
				if ( input == nullptr )
				{
					throw GraphicException(
						"No texture input of pass '{}' is bound to parameter '{}' of program '{}'",
						p_pass.name,
						parameter.name,
						p_program.name
					);
				}

				assert( input->secondary );
				resolved.emplace_back( parameter.kind, input->primary, input->secondary, parameter.binding );
				continue;
			}

			const std::optional<Key> bufferKey = findBufferKey( p_pass, p_program, p_resources, parameter.name );
			if ( not bufferKey )
			{
				throw GraphicException(
					"No buffer is bound to parameter '{}' of program '{}'", parameter.name, p_program.name
				);
			}

			resolved.emplace_back( parameter.kind, *bufferKey, std::nullopt, parameter.binding );
		}

		return resolved;
	}

	std::optional<Desc::Buffer> programUniformBuffer( const Desc::Program & p_program )
	{
		using namespace Desc;

		if ( p_program.uniforms.empty() )
		{
			return std::nullopt;
		}

		Buffer buffer;
		buffer.name		  = p_program.name;
		buffer.usage	  = E_BUFFER_USAGE::UNIFORM;
		buffer.mutability = E_BUFFER_MUTABILITY::IMMUTABLE;
		buffer.access	  = E_BUFFER_ACCESS::NONE;
		buffer.frequency  = E_UPDATE_FREQUENCY::DYNAMIC;
		buffer.values	  = p_program.uniforms;

		return buffer;
	}

	void checkProgramUniforms( const Desc::Program & p_program, const std::vector<Shader::Parameter> & p_parameters )
	{
		using namespace Desc;

		const auto it = std::ranges::find_if(
			p_parameters,
			[]( const Shader::Parameter & p_parameter ) { return p_parameter.name == PROGRAM_UNIFORMS_PARAMETER; }
		);
		if ( it == p_parameters.end() )
		{
			if ( not p_program.uniforms.empty() )
			{
				throw GraphicException(
					"Program '{}' declares uniforms but its shader has no '{}' parameter",
					p_program.name,
					PROGRAM_UNIFORMS_PARAMETER
				);
			}
			return;
		}

		if ( it->kind != Shader::E_PARAMETER_KIND::UNIFORM_BUFFER )
		{
			throw GraphicException(
				"Parameter '{}' of program '{}' must be a ConstantBuffer", PROGRAM_UNIFORMS_PARAMETER, p_program.name
			);
		}

		if ( it->fields.size() != p_program.uniforms.size() )
		{
			throw GraphicException(
				"Program '{}' declares {} uniforms, its shader expects {}",
				p_program.name,
				p_program.uniforms.size(),
				it->fields.size()
			);
		}

		BinaryBuffer<E_LAYOUT_TYPE::Std140> layout;
		for ( size_t i = 0; i < p_program.uniforms.size(); ++i )
		{
			const UniformValue &		 uniform = p_program.uniforms[ i ];
			const Shader::UniformField & field	 = it->fields[ i ];
			const size_t				 offset	 = layout.write( uniform );

			if ( uniform.name != field.name || offset != field.offset )
			{
				throw GraphicException(
					"Uniform {} of program '{}' is '{}' at offset {}, its shader expects '{}' at offset {}",
					i,
					p_program.name,
					uniform.name,
					offset,
					field.name,
					field.offset
				);
			}
		}
	}

} // namespace VTX::Renderer::Context::ParameterBinding
