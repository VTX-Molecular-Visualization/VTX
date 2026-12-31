#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/context/interop.hpp"
#include "renderer/context/option.hpp"
#include "renderer/context/render_target.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/struct_infos.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace VTX::Renderer::Context::Backend
{
	/**
	 * @brief Empty backend (fallback, no-renderer mode or CI).
	 */
	class Null
	{
	  public:
		void resize( uint32_t, uint32_t, const Desc::PassList &, const Desc::ResourceMap<Desc::Texture> & ) {}

		void setBufferData( const Desc::Key &, SpanBytes, size_t ) {}

		std::vector<InteropBufferMapping> mapInteropBuffers( E_INTEROP_API, std::span<const Desc::Key> ) { return {}; }

		void unmapInteropBuffers( E_INTEROP_API, std::span<const InteropBufferMapping> ) {}

		void unregisterInteropBuffer( E_INTEROP_API, const Desc::Key & ) {}

		InteropAvailability interopAvailability( E_INTEROP_API ) const { return {}; }

		std::vector<std::byte> getTextureData(
			const Desc::Key &,
			std::optional<Desc::E_FORMAT>,
			std::optional<size_t>,
			std::optional<size_t>
		) const
		{ return {}; }

		void setTextureData( const Desc::Key &, SpanBytes, std::optional<size_t>, std::optional<size_t> ) {}

		void setRenderTarget( E_RENDER_TARGET ) {}

		void setOption( E_OPTION, bool ) {}

		void fillInfos( StructInfos & ) const {}
	};
} // namespace VTX::Renderer::Context::Backend
