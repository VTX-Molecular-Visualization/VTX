#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/context/interop.hpp"
#include "renderer/context/option.hpp"
#include "renderer/context/parameter_binding.hpp"
#include "renderer/context/render_target.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/shader/compiled_program.hpp"
#include "renderer/shader/slang_compiler.hpp"
#include "renderer/struct_infos.hpp"
#include <concepts>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace VTX::Renderer::Context::Backend
{
	/**
	 * @brief Concept that describes a graphic backend.
	 */
	template<typename B>
	concept BaseBackend = requires(
		B &										 p_backend,
		const B &								 p_constBackend,
		const Desc::PassList &					 p_passes,
		const Desc::ResourceMap<Desc::Texture> & p_textures,
		const Desc::Key &						 p_key,
		std::span<const Desc::Key>				 p_keys,
		std::span<const InteropBufferMapping>	 p_mappings,
		StructInfos &							 p_infos
	) {
		p_backend.resize( uint32_t {}, uint32_t {}, p_passes, p_textures );
		p_backend.setBufferData( p_key, SpanBytes {}, size_t {} );
		{ p_backend.mapInteropBuffers( E_INTEROP_API {}, p_keys ) } -> std::same_as<std::vector<InteropBufferMapping>>;
		p_backend.unmapInteropBuffers( E_INTEROP_API {}, p_mappings );
		p_backend.unregisterInteropBuffer( E_INTEROP_API {}, p_key );
		{ p_constBackend.interopAvailability( E_INTEROP_API {} ) } -> std::same_as<InteropAvailability>;
		{
			p_constBackend.getTextureData(
				Desc::Key {}, std::optional<Desc::E_FORMAT> {}, std::optional<size_t> {}, std::optional<size_t> {}
			)
		} -> std::same_as<std::vector<std::byte>>;
		p_backend.setTextureData( Desc::Key {}, SpanBytes {}, std::optional<size_t> {}, std::optional<size_t> {} );
		p_backend.setRenderTarget( E_RENDER_TARGET {} );
		p_backend.setOption( E_OPTION {}, bool {} );
		p_constBackend.fillInfos( p_infos );
	};

	/**
	 * @brief Concept that describes a backend able to record and execute a render queue.
	 */
	template<typename B>
	concept CommandBackend = BaseBackend<B>
							 && requires(
								 B &												  p_backend,
								 const B &											  p_constBackend,
								 const Desc::Key &									  p_key,
								 const Desc::Pass &									  p_pass,
								 const Desc::Program &								  p_program,
								 const Desc::ResourceMap<Desc::Texture> &			  p_textures,
								 std::span<const ParameterBinding::ResolvedParameter> p_parameters
							 ) {
									{ B::SHADER_TARGET } -> std::convertible_to<Shader::E_TARGET>;
									{ p_constBackend.width() } -> std::same_as<uint32_t>;
									{ p_constBackend.height() } -> std::same_as<uint32_t>;
									p_backend.beginBuild();
									p_backend.endBuild();
									{
										p_backend.getOrCreateTexture( p_key, Desc::Texture {} )
									} -> std::same_as<Desc::Handle>;
									{
										p_backend.getOrCreateSampler( p_key, Desc::Sampler {} )
									} -> std::same_as<Desc::Handle>;
									{
										p_backend.getOrCreateBuffer( p_key, Desc::Buffer {} )
									} -> std::same_as<Desc::Handle>;
									{
										p_backend.getOrCreateFramebuffer( p_pass, p_textures, bool {} )
									} -> std::same_as<Desc::Handle>;
									{ p_backend.findProgram( p_program ) } -> std::same_as<std::optional<Desc::Handle>>;
									{
										p_backend.createProgram( p_program, Shader::CompiledProgram {} )
									} -> std::same_as<Desc::Handle>;
									{
										p_constBackend.programParameters( Desc::Handle {} )
									} -> std::same_as<const std::vector<Shader::Parameter> &>;
									{ p_backend.createResourceTable( p_parameters ) } -> std::same_as<Desc::Handle>;
									{ p_constBackend.bufferHandle( p_key ) } -> std::same_as<Desc::Handle>;
									{ p_constBackend.programHandle( p_key ) } -> std::same_as<Desc::Handle>;
									{ p_constBackend.targetFramebuffer() } -> std::same_as<Desc::Handle>;
									p_constBackend.executor();
								};
} // namespace VTX::Renderer::Context::Backend
