#pragma once

#include "renderer/descriptors.hpp"
#include <cstddef>
#include <cstdint>

namespace VTX::Renderer::Context
{
	/**
	 * @brief External compute APIs that can interop with renderer-owned resources.
	 */
	enum struct E_INTEROP_API : uint8_t
	{
		CUDA,
		OPTIX
	};

	/**
	 * @brief Information about the availability of interop with other backends.
	 */
	struct InteropAvailability
	{
		/**
		 * @brief Shipped with this build.
		 */
		bool compiled = false;
		/**
		 * @brief Initlialized at runtime.
		 */
		bool runtime = false;

		/**
		 * @brief Availability.
		 */
		bool available() const noexcept { return compiled && runtime; }
	};

	/**
	 * @brief Buffer mapping for interop with external compute backends.
	 */
	struct InteropBufferMapping
	{
		/**
		 * @brief Key of the mapped buffer.
		 */
		Desc::Key key;
		/**
		 * @brief Generic device pointer.
		 */
		void * devicePtr = nullptr;

		/**
		 * @brief Size of the mapped buffer.
		 */
		size_t size = 0;
	};
} // namespace VTX::Renderer::Context
