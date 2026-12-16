#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/context/command_buffer.hpp"
#include "renderer/descriptors.hpp"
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
	concept GraphicBackend = requires(
		B &											p_backend,
		const B &									p_constBackend,
		const Desc::RenderQueue &					p_queue,
		const Desc::Resources &						p_resources,
		CommandBuffer &								p_commands,
		const Desc::PassList &						p_passes,
		const Desc::ResourceMap<Desc::Texture> &	p_textures,
		const Desc::Key &							p_key,
		std::span<const Desc::Key>					p_keys,
		std::span<const Desc::InteropBufferMapping> p_mappings,
		StructInfos &								p_infos
	)
	{
		p_backend.build( p_queue, p_resources, p_commands );
		p_backend.resize( uint32_t {}, uint32_t {}, p_passes, p_textures );
		p_backend.setBufferData( p_key, SpanBytes {}, size_t {} );
		{
			p_backend.mapInteropBuffers( Desc::E_INTEROP_API {}, p_keys )
		} -> std::same_as<std::vector<Desc::InteropBufferMapping>>;
		p_backend.unmapInteropBuffers( Desc::E_INTEROP_API {}, p_mappings );
		p_backend.unregisterInteropBuffer( Desc::E_INTEROP_API {}, p_key );
		{ p_constBackend.interopAvailability( Desc::E_INTEROP_API {} ) } -> std::same_as<Desc::InteropAvailability>;
		{
			p_constBackend.getTextureData(
				Desc::Key {}, std::optional<Desc::E_FORMAT> {}, std::optional<size_t> {}, std::optional<size_t> {}
			)
		} -> std::same_as<std::vector<std::byte>>;
		p_backend.setTextureData( Desc::Key {}, SpanBytes {}, std::optional<size_t> {}, std::optional<size_t> {} );
		p_backend.setRenderTarget( Desc::E_RENDER_TARGET {} );
		p_backend.setOption( Desc::E_OPTION {}, bool {} );
		p_constBackend.fillInfos( p_infos );
	};
} // namespace VTX::Renderer::Context::Backend
