#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/context/backend/gl/buffer.hpp"
#include "renderer/context/backend/gl/context.hpp"
#include "renderer/context/backend/gl/cuda_interop.hpp"
#include "renderer/context/backend/gl/framebuffer.hpp"
#include "renderer/context/backend/gl/include_opengl.hpp"
#include "renderer/context/backend/gl/pass_timer.hpp"
#include "renderer/context/backend/gl/program.hpp"
#include "renderer/context/backend/gl/sampler.hpp"
#include "renderer/context/backend/gl/struct_opengl_infos.hpp"
#include "renderer/context/backend/gl/texture.hpp"
#include "renderer/context/backend/gl/vertex_array.hpp"
#include "renderer/context/context_info.hpp"
#include "renderer/context/interop.hpp"
#include "renderer/context/option.hpp"
#include "renderer/context/parameter_binding.hpp"
#include "renderer/context/render_target.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/resource_handler.hpp"
#include "renderer/shader/compiled_program.hpp"
#include "renderer/shader/slang_compiler.hpp"
#include "renderer/struct_infos.hpp"
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace VTX::Renderer::Context::Executor
{
	class OpenGL;
} // namespace VTX::Renderer::Context::Executor

namespace VTX::Renderer::Context::Backend
{
	/**
	 * @brief OpenGL backend.
	 */
	class OpenGL
	{
	  public:
		/**
		 * @brief Texture binding info.
		 */
		struct TextureBinding
		{
			Desc::Handle  texture;
			Desc::Handle  sampler;
			Desc::Binding unit;
		};

		/**
		 * @brief Buffer binding info.
		 */
		struct BufferBinding
		{
			Desc::Handle  buffer = Desc::NO_HANDLE;
			GLenum		  target = GL_INVALID_INDEX;
			Desc::Binding binding {};
		};

		/**
		 * @brief Resource table per program.
		 */
		struct ResourceTable
		{
			std::vector<TextureBinding> textures;
			std::vector<BufferBinding>	buffers;
		};

		/**
		 * @brief Shading language of the programs.
		 */
		static constexpr Shader::E_TARGET SHADER_TARGET = Shader::E_TARGET::GLSL;

		/**
		 * @brief Default constructor.
		 */
		OpenGL( size_t p_width, size_t p_height, const Context::HeadlessContextInfo & );
		OpenGL( size_t p_width, size_t p_height, const Context::OpenGLSurface & );
		~OpenGL();

		/**
		 * @brief Output size.
		 */
		uint32_t width() const noexcept { return _width; }

		uint32_t height() const noexcept { return _height; }

		/**
		 * @brief Start and end a build: resources not requested in between are purged, except programs.
		 */
		void beginBuild();
		void endBuild();

		/**
		 * @brief Get or create resources.
		 */
		Desc::Handle getOrCreateTexture( const Desc::Key &, const Desc::Texture & );
		Desc::Handle getOrCreateSampler( const Desc::Key &, const Desc::Sampler & );
		Desc::Handle getOrCreateBuffer( const Desc::Key &, const Desc::Buffer & );
		Desc::Handle getOrCreateFramebuffer( const Desc::Pass &, const Desc::ResourceMap<Desc::Texture> &, bool );

		/**
		 * @brief Programs.
		 */
		std::optional<Desc::Handle>			   findProgram( const Desc::Program & );
		Desc::Handle						   createProgram( const Desc::Program &, Shader::CompiledProgram );
		const std::vector<Shader::Parameter> & programParameters( Desc::Handle ) const;

		/**
		 * @brief Create the resource table of a program for the current build.
		 */
		Desc::Handle createResourceTable( std::span<const ParameterBinding::ResolvedParameter> );

		/**
		 * @brief Handles of existing resources.
		 */
		Desc::Handle bufferHandle( const Desc::Key & p_key ) const { return _buffers.handle( p_key ); }

		Desc::Handle programHandle( const Desc::Key & p_key ) const { return _programs.handle( p_key ); }

		/**
		 * @brief Framebuffer the last pass renders into.
		 */
		Desc::Handle targetFramebuffer() const noexcept { return _target; }

		/**
		 * @brief Resize textures.
		 */
		void resize( uint32_t, uint32_t, const Desc::PassList &, const Desc::ResourceMap<Desc::Texture> & );

		/**
		 * @brief Swap buffers.
		 */
		void swap() const noexcept;

		/**
		 * @brief Set data to a buffer.
		 */
		void setBufferData( const Desc::Key &, SpanBytes, size_t );

		/**
		 * @brief Map graphics buffers to an external compute backend pointer.
		 */
		std::vector<InteropBufferMapping> mapInteropBuffers( E_INTEROP_API, std::span<const Desc::Key> );
		void							  unmapInteropBuffers( E_INTEROP_API, std::span<const InteropBufferMapping> );
		void							  unregisterInteropBuffer( E_INTEROP_API, const Desc::Key & );

		/**
		 * @brief Query external API availability for graphics interop.
		 */
		InteropAvailability interopAvailability( E_INTEROP_API ) const;

		/**
		 * @brief Get texture data at a given pixel, or full texture.
		 */
		std::vector<std::byte> getTextureData(
			const Desc::Key &,
			std::optional<Desc::E_FORMAT>,
			std::optional<size_t>,
			std::optional<size_t>
		) const;

		/**
		 * @brief Set texture data.
		 */
		void setTextureData(
			const Desc::Key &,
			SpanBytes,
			std::optional<size_t> p_width  = {},
			std::optional<size_t> p_height = {}
		);

		/**
		 * @brief Set render target.
		 */
		void setRenderTarget( E_RENDER_TARGET );

		/**
		 * @brief Set default fbno id.
		 */
		void setDefaultFramebuffer( const uint32_t p_id ) noexcept { _defaultFramebufferId = p_id; }

		/**
		 * @brief Set options.
		 */
		void setOption( E_OPTION, bool );

		/**
		 * @brief Fill backend infos.
		 */
		void fillInfos( StructInfos & p_infos ) const;

		/**
		 * @brief Get the executor.
		 */
		Executor::OpenGL executor() const noexcept;

		/**
		 * @brief Resources accessors.
		 */
		const ResourceTable & resourceTable( const Desc::Handle p_handle ) const noexcept
		{
			assert( p_handle < _resourceTables.size() );
			return _resourceTables[ p_handle ];
		}

		const GL::Framebuffer & framebuffer( const Desc::Handle p_handle ) const noexcept
		{ return _framebuffers.get( p_handle ); }

		const GL::Texture & texture( const Desc::Handle p_handle ) const noexcept { return _textures.get( p_handle ); }

		const GL::Sampler & sampler( const Desc::Handle p_handle ) const noexcept { return _samplers.get( p_handle ); }

		const GL::Program & program( const Desc::Handle p_handle ) const noexcept { return _programs.get( p_handle ); }

		const GL::Buffer & buffer( const Desc::Handle p_handle ) const noexcept { return _buffers.get( p_handle ); }

		const GL::VertexArray & vertexArray() const noexcept
		{
			assert( _vertexArray.has_value() );
			return *_vertexArray;
		}

		/**
		 * Timer controls.
		 */
		void syncPassTimer() const;

		GL::PassTimer * passTimer() const noexcept { return _passTimer.get(); }

	  private:
		/**
		 * @brief Current width and height.
		 */
		uint32_t _width;
		uint32_t _height;

		/**
		 * @brief Context.
		 */
		std::optional<GL::GLContextWrapper> _glContext;
		Context::OpenGLSurface				_externalContext;

		/**
		 * @brief Render target (default framebuffer or offscreen).
		 */
		Desc::Handle _default			   = Desc::NO_HANDLE;
		Desc::Handle _offscreen			   = Desc::NO_HANDLE;
		Desc::Handle _target			   = Desc::NO_HANDLE;
		GLuint		 _defaultFramebufferId = 0;

		/**
		 * @brief Empty vertex array: geometry is pulled from shader buffers.
		 */
		std::optional<GL::VertexArray> _vertexArray;

		/**
		 * @brief Resource pools.
		 */
		ResourceHandler<GL::Framebuffer>					   _framebuffers;
		ResourceHandler<GL::Buffer, Desc::Key, Desc::Buffer>   _buffers;
		ResourceHandler<GL::Texture, Desc::Key, Desc::Texture> _textures;
		ResourceHandler<GL::Sampler, Desc::Key, Desc::Sampler> _samplers;
		ResourceHandler<GL::Program, Desc::Key, Desc::Program> _programs;
		std::vector<ResourceTable>							   _resourceTables;

		/**
		 * @brief Interop with CUDA.
		 */
		GL::CudaInterop _cudaInterop;

		/**
		 * Measure tool.
		 */
		bool								   _gpuTiming = false;
		mutable std::unique_ptr<GL::PassTimer> _passTimer;

		/**
		 * @brief Private shared constructor.
		 */
		OpenGL( size_t p_width, size_t p_height );

		/**
		 * @brief Init OpenGL functions.
		 */
		void _initOpenGL();

		/**
		 * @brief Bind resources.
		 */
		void _attachTexturesToFramebuffer( const Desc::Pass &, const Desc::ResourceMap<Desc::Texture> & );

		static constexpr std::string_view DEFAULT_FBO = "Default";

		/**
		 * @brief Specs.
		 */
		GL::StructOpenglInfos _openglInfos;
		void				  _getOpenglInfos();
	};
} // namespace VTX::Renderer::Context::Backend
