#pragma once

#include "renderer/context/backend/concept.hpp"
#include "renderer/context/command_buffer.hpp"
#include "renderer/context/parameter_binding.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/shader/slang_compiler.hpp"
#include <cassert>
#include <memory>
#include <optional>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <utility>
#include <vector>

namespace VTX::Renderer::Context
{
	/**
	 * @brief Record the command buffer of a render queue.
	 */
	template<Backend::CommandBackend B>
	class Recorder
	{
	  public:
		/**
		 * @brief Constructor.
		 */
		Recorder( B & p_backend, const Shader::SlangCompiler & p_compiler ) :
			_backend( p_backend ), _compiler( p_compiler )
		{
		}

		/**
		 * @brief Record the command buffer of a given render queue.
		 */
		void record(
			const Desc::RenderQueue & p_renderQueue,
			const Desc::Resources &	  p_resources,
			CommandBuffer &			  p_commands
		)
		{
			using namespace Desc;

			_backend.beginBuild();
			_createResources( p_renderQueue, p_resources );

			for ( const Pass * const pass : p_renderQueue )
			{
				const PassID passID = p_commands.beginPass( *pass );

				if ( pass->type == E_PASS_TYPE::GRAPHICS )
				{
					_recordGraphicsPass( *pass, pass == p_renderQueue.back(), p_resources, p_commands );
				}
				else if ( pass->type == E_PASS_TYPE::COMPUTE )
				{
					_recordComputePass( *pass, p_resources, p_commands );
				}

				p_commands.endPass( passID );
			}

			_backend.endBuild();
		}

		/**
		 * @brief Compile all programs in the given passes.
		 */
		void compilePrograms( const Desc::PassList & p_passes )
		{
			for ( const std::unique_ptr<Desc::Pass> & pass : p_passes )
			{
				for ( const Desc::Program & program : pass->programs )
				{
					_createProgram( program );
				}
			}
		}

	  private:
		B &							  _backend;
		const Shader::SlangCompiler & _compiler;

		/**
		 * @brief Create all resources in the given backend.
		 */
		void _createResources( const Desc::RenderQueue & p_renderQueue, const Desc::Resources & p_resources )
		{
			using namespace Desc;

			for ( const auto & [ key, texture ] : p_resources.textures )
			{
				_backend.getOrCreateTexture( key, texture );
			}
			for ( const auto & [ key, sampler ] : p_resources.samplers )
			{
				_backend.getOrCreateSampler( key, sampler );
			}
			for ( const auto & [ key, buffer ] : p_resources.buffers )
			{
				_backend.getOrCreateBuffer( key, buffer );
			}

			for ( const Pass * const pass : p_renderQueue )
			{
				for ( const Program & program : pass->programs )
				{
					const std::optional<Buffer> uniformBuffer = ParameterBinding::programUniformBuffer( program );
					if ( uniformBuffer )
					{
						_backend.getOrCreateBuffer( uniformBuffer->name, *uniformBuffer );
					}

					_createProgram( program );
				}
			}
		}

		/**
		 * @brief Create a program in the given backend.
		 */
		void _createProgram( const Desc::Program & p_program )
		{
			if ( _backend.findProgram( p_program ) )
			{
				return;
			}

			Shader::CompiledProgram compiled
				= _compiler.compile( p_program.shader, B::SHADER_TARGET, p_program.entryPoints );
			ParameterBinding::checkProgramUniforms( p_program, compiled.parameters );
			_backend.createProgram( p_program, std::move( compiled ) );
		}

		/**
		 * @brief Record a graphics pass.
		 */
		void _recordGraphicsPass(
			const Desc::Pass &		p_pass,
			const bool				p_isLast,
			const Desc::Resources & p_resources,
			CommandBuffer &			p_commands
		)
		{
			using namespace Desc;

			const Handle framebuffer = _backend.getOrCreateFramebuffer( p_pass, p_resources.textures, p_isLast );

			const Size2DAbsolute size	= _passSize( p_pass, p_isLast, p_resources );
			const E_SETTING		 flags	= _settingFlags( p_pass.settings );
			const Handle		 target = p_isLast ? _backend.targetFramebuffer() : framebuffer;

			PayloadBeginPass beginPass { target, flags, size.width, size.height, p_pass.clearColor };
			_setColorOutputs( p_pass, p_resources, beginPass );
			p_commands.push<E_COMMAND::BEGIN_PASS>( beginPass );

			for ( const Program & program : p_pass.programs )
			{
				const Handle hProgram = _bindResources( p_pass, program, p_resources, p_commands );
				_recordDraw( program, hProgram, p_resources, p_commands );
			}

			p_commands.push<E_COMMAND::END_PASS>( PayloadEndPass { framebuffer, flags } );

			if ( p_isLast )
			{
				p_commands.push<E_COMMAND::PRESENT>();
			}
		}

		/**
		 * @brief Record a compute pass.
		 */
		void _recordComputePass(
			const Desc::Pass &		p_pass,
			const Desc::Resources & p_resources,
			CommandBuffer &			p_commands
		)
		{
			using namespace Desc;

			for ( const Program & program : p_pass.programs )
			{
				const Handle hProgram = _bindResources( p_pass, program, p_resources, p_commands );

				if ( program.dispatch )
				{
					PayloadDispatch pDispatch { { .program = hProgram } };
					pDispatch.barriers = program.dispatch->barriers;
					pDispatch.groupX   = program.dispatch->groupX;
					pDispatch.groupY   = program.dispatch->groupY;
					pDispatch.groupZ   = program.dispatch->groupZ;
					p_commands.push<E_COMMAND::DISPATCH>( pDispatch );
				}
				else if ( program.dispatchIndirect )
				{
					PayloadDispatchIndirect pDispatch { { .program = hProgram } };
					pDispatch.barriers		 = program.dispatchIndirect->barriers;
					pDispatch.indirectBuffer = _backend.bufferHandle( program.dispatchIndirect->indirectBuffer );
					pDispatch.offset		 = program.dispatchIndirect->offset;
					p_commands.push<E_COMMAND::DISPATCH_INDIRECT>( pDispatch );
				}
			}
		}

		/**
		 * @brief Bind the resources for a given program.
		 */
		Desc::Handle _bindResources(
			const Desc::Pass &		p_pass,
			const Desc::Program &	p_program,
			const Desc::Resources & p_resources,
			CommandBuffer &			p_commands
		)
		{
			const Desc::Handle hProgram = _backend.programHandle( p_program.name );

			const std::vector<ParameterBinding::ResolvedParameter> parameters
				= ParameterBinding::resolveProgramParameters(
					p_pass, p_program, p_resources, _backend.programParameters( hProgram )
				);
			const PayloadBindResources pBindResources { _backend.createResourceTable( parameters ) };
			p_commands.push<E_COMMAND::BIND_RESOURCES>( pBindResources );

			return hProgram;
		}

		/**
		 * @brief Record a draw call.
		 */
		void _recordDraw(
			const Desc::Program &	p_program,
			const Desc::Handle		p_hProgram,
			const Desc::Resources & p_resources,
			CommandBuffer &			p_commands
		)
		{
			using namespace Desc;

			if ( not p_program.drawCall )
			{
				PayloadDraw pDraw { { .program = p_hProgram, .primitive = E_PRIMITIVE::TRIANGLES } };
				pDraw.first = 0;
				pDraw.count = 3;
				p_commands.push<E_COMMAND::DRAW>( pDraw );
				return;
			}

			const DrawCall & drawCall = *p_program.drawCall;
			const auto		 it		  = p_resources.geometries.find( drawCall.geometry );
			assert( it != p_resources.geometries.end() );
			const Geometry &  geometry	= it->second;
			const bool		  indexed	= geometry.indiceBuffer.has_value() && geometry.verticesPerIndex == 0;
			const E_PRIMITIVE primitive = drawCall.primitive;

			if ( not geometry.indirectBuffer )
			{
				if ( indexed )
				{
					PayloadDrawIndexed pDraw { { .program = p_hProgram, .primitive = primitive } };
					pDraw.indexBuffer = _backend.bufferHandle( *geometry.indiceBuffer );
					pDraw.first		  = drawCall.range.first;
					pDraw.count		  = drawCall.range.count;
					p_commands.push<E_COMMAND::DRAW_INDEXED>( pDraw );
				}
				else
				{
					PayloadDraw pDraw { { .program = p_hProgram, .primitive = primitive } };
					pDraw.first = drawCall.range.first;
					pDraw.count = drawCall.range.count;
					p_commands.push<E_COMMAND::DRAW>( pDraw );
				}
				return;
			}

			const Handle hIndirectBuffer = _backend.bufferHandle( *geometry.indirectBuffer );
			if ( indexed )
			{
				PayloadDrawIndexedIndirect pDraw { { .program = p_hProgram, .primitive = primitive } };
				pDraw.indirectBuffer = hIndirectBuffer;
				pDraw.indiceBuffer	 = _backend.bufferHandle( *geometry.indiceBuffer );
				pDraw.countOffset	 = DRAW_INDIRECT_COUNT_OFFSET;
				pDraw.commandOffset	 = DRAW_INDIRECT_COMMANDS_OFFSET;
				pDraw.commandStride	 = DRAW_INDEXED_INDIRECT_RECORD_SIZE;
				p_commands.push<E_COMMAND::DRAW_INDEXED_INDIRECT>( pDraw );
			}
			else
			{
				PayloadDrawIndirect pDraw { { .program = p_hProgram, .primitive = primitive } };
				pDraw.indirectBuffer = hIndirectBuffer;
				pDraw.countOffset	 = DRAW_INDIRECT_COUNT_OFFSET;
				pDraw.commandOffset	 = DRAW_INDIRECT_COMMANDS_OFFSET;
				pDraw.commandStride	 = DRAW_INDIRECT_RECORD_SIZE;
				p_commands.push<E_COMMAND::DRAW_INDIRECT>( pDraw );
			}
		}

		/**
		 * @brief Get the size of a pass (to handle downsampling).
		 */
		Desc::Size2DAbsolute _passSize(
			const Desc::Pass &		p_pass,
			const bool				p_isLast,
			const Desc::Resources & p_resources
		) const
		{
			using namespace Desc;

			if ( p_isLast )
			{
				return { _backend.width(), _backend.height() };
			}

			for ( const ResourceBinding & output : p_pass.outputs )
			{
				if ( output.type != E_RESOURCE_TYPE::TEXTURE )
				{
					continue;
				}

				const auto it = p_resources.textures.find( output.primary );
				assert( it != p_resources.textures.end() );
				return resolveSize( it->second.size, _backend.width(), _backend.height() );
			}

			return { _backend.width(), _backend.height() };
		}

		/**
		 * @brief Set the color outputs of a pass.
		 */
		static void _setColorOutputs(
			const Desc::Pass &		p_pass,
			const Desc::Resources & p_resources,
			PayloadBeginPass &		p_payload
		)
		{
			using namespace Desc;

			for ( const ResourceBinding & output : p_pass.outputs )
			{
				if ( output.type != E_RESOURCE_TYPE::TEXTURE )
				{
					continue;
				}

				const auto it = p_resources.textures.find( output.primary );
				assert( it != p_resources.textures.end() );
				if ( isDepth( it->second.format ) )
				{
					continue;
				}

				if ( p_payload.colorOutputCount >= MAX_COLOR_OUTPUTS )
				{
					throw GraphicException(
						"Pass '{}' has too many color outputs, at most {} are supported", p_pass.name, MAX_COLOR_OUTPUTS
					);
				}

				p_payload.colorOutputs[ p_payload.colorOutputCount++ ]
					= PayloadBeginPass::ColorOutput { output.blend, isInteger( it->second.format ) };
			}
		}

		/**
		 * @brief Get the flags of a pass.
		 */
		static Desc::E_SETTING _settingFlags( const std::vector<Desc::E_SETTING> & p_settings )
		{
			Desc::E_SETTING flags {};
			for ( const Desc::E_SETTING setting : p_settings )
			{
				flags |= setting;
			}
			return flags;
		}
	};
} // namespace VTX::Renderer::Context
