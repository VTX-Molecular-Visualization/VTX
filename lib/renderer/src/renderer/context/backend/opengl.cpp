#include "renderer/context/backend/opengl.hpp"
#include "renderer/binary_buffer.hpp"
#include "renderer/context/backend/gl/debug.hpp"
#include "renderer/context/context_info.hpp"
#include "renderer/context/executor/opengl.hpp"
#include <numeric>
#include <string>
#include <util/constants.hpp>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <utility>

namespace
{
	using namespace VTX;
	using namespace VTX::Renderer;

	struct GLPixelFormat
	{
		GLenum	internalFormat = 0; // glTextureStorage2D
		GLenum	uploadFormat   = 0; // glTextureSubImage2D / glClearTexImage
		GLenum	uploadType	   = 0; // glTextureSubImage2D / glClearTexImage
		uint8_t bytesPerPixel  = 0;
		bool	isInteger	   = false;
		bool	isDepth		   = false;
	};

	/**
	 * @brief All GL mapping.
	 */
	constexpr GLPixelFormat _toGL( const Desc::E_FORMAT p_format ) noexcept
	{
		using namespace Desc;

		switch ( p_format )
		{
		case E_FORMAT::RGBA8UI: return { GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, false, false };
		case E_FORMAT::SRGB8_ALPHA8: return { GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, false, false };
		case E_FORMAT::RGB16F: return { GL_RGB16F, GL_RGB, GL_HALF_FLOAT, 6, false, false };
		case E_FORMAT::RGBA16F: return { GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, 8, false, false };
		case E_FORMAT::RGBA32F: return { GL_RGBA32F, GL_RGBA, GL_FLOAT, 16, false, false };
		case E_FORMAT::R16F: return { GL_R16F, GL_RED, GL_HALF_FLOAT, 2, false, false };
		case E_FORMAT::R32F: return { GL_R32F, GL_RED, GL_FLOAT, 4, false, false };
		case E_FORMAT::R8UI: return { GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1, false, false };
		case E_FORMAT::RG32UI: return { GL_RG32UI, GL_RG_INTEGER, GL_UNSIGNED_INT, 8, true, false };
		case E_FORMAT::RGBA32UI: return { GL_RGBA32UI, GL_RGBA_INTEGER, GL_UNSIGNED_INT, 16, true, false };
		case E_FORMAT::DEPTH_COMPONENT32F:
			return { GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, 4, false, true };
		default: assert( false ); return {};
		}
	}

	constexpr GLenum _toGL( const Desc::E_WRAPPING p_wrapping ) noexcept
	{
		using namespace Desc;

		switch ( p_wrapping )
		{
		case E_WRAPPING::REPEAT: return GL_REPEAT;
		case E_WRAPPING::MIRRORED_REPEAT: return GL_MIRRORED_REPEAT;
		case E_WRAPPING::CLAMP_TO_EDGE: return GL_CLAMP_TO_EDGE;
		case E_WRAPPING::CLAMP_TO_BORDER: return GL_CLAMP_TO_BORDER;
		case E_WRAPPING::MIRROR_CLAMP_TO_EDGE: return GL_MIRROR_CLAMP_TO_EDGE;
		default: assert( false ); return GL_INVALID_INDEX;
		}
	}

	constexpr GLenum _toGL( const Desc::E_TEXTURE_TARGET p_target ) noexcept
	{
		using namespace Desc;

		switch ( p_target )
		{
		case E_TEXTURE_TARGET::TEXTURE_2D: return GL_TEXTURE_2D;
		case E_TEXTURE_TARGET::CUBEMAP: return GL_TEXTURE_CUBE_MAP;
		default: assert( false ); return GL_INVALID_INDEX;
		}
	}

	constexpr GLenum _toGL( const Desc::E_FILTERING p_filtering ) noexcept
	{
		using namespace Desc;

		switch ( p_filtering )
		{
		case E_FILTERING::NEAREST: return GL_NEAREST;
		case E_FILTERING::LINEAR: return GL_LINEAR;
		case E_FILTERING::NEAREST_MIPMAP_NEAREST: return GL_NEAREST_MIPMAP_NEAREST;
		case E_FILTERING::LINEAR_MIPMAP_NEAREST: return GL_LINEAR_MIPMAP_NEAREST;
		case E_FILTERING::NEAREST_MIPMAP_LINEAR: return GL_NEAREST_MIPMAP_LINEAR;
		case E_FILTERING::LINEAR_MIPMAP_LINEAR: return GL_LINEAR_MIPMAP_LINEAR;
		default: assert( false ); return GL_INVALID_INDEX;
		}
	}

	constexpr GLbitfield _toGLStorageFlags(
		const Desc::E_BUFFER_ACCESS	   p_access,
		const Desc::E_UPDATE_FREQUENCY p_freq
	)
	{
		using namespace Desc;

		GLbitfield flags = 0;

		switch ( p_access )
		{
		case E_BUFFER_ACCESS::NONE: break;
		case E_BUFFER_ACCESS::READ: flags |= GL_MAP_READ_BIT; break;
		case E_BUFFER_ACCESS::WRITE: flags |= GL_MAP_WRITE_BIT; break;
		case E_BUFFER_ACCESS::READ_WRITE:
		{
			flags |= GL_MAP_READ_BIT;
			flags |= GL_MAP_WRITE_BIT;
			break;
		}
		default: assert( false ); return 0;
		}

		switch ( p_freq )
		{
		case E_UPDATE_FREQUENCY::STATIC: break;
		case E_UPDATE_FREQUENCY::DYNAMIC:
		case E_UPDATE_FREQUENCY::STREAM: flags |= GL_DYNAMIC_STORAGE_BIT; break;
		default: assert( false ); return 0;
		}

		return flags;
	}

	constexpr GLenum _toGL( const Desc::E_UPDATE_FREQUENCY p_freq ) noexcept
	{
		using namespace Desc;

		switch ( p_freq )
		{
		case E_UPDATE_FREQUENCY::STATIC: return GL_STATIC_DRAW;
		case E_UPDATE_FREQUENCY::DYNAMIC: return GL_DYNAMIC_DRAW;
		case E_UPDATE_FREQUENCY::STREAM: return GL_STREAM_DRAW;
		default: assert( false ); return GL_INVALID_INDEX;
		}
	}

	GLADapiproc loadExternalProc( void * const p_userPtr, const char * const p_name ) noexcept
	{
		try
		{
			const auto & getProcAddress = *static_cast<const std::function<void *( const char * )> *>( p_userPtr );
			return reinterpret_cast<GLADapiproc>( getProcAddress( p_name ) );
		}
		catch ( ... )
		{
			return nullptr;
		}
	}

} // namespace

namespace VTX::Renderer::Context::Backend
{
	OpenGL::OpenGL( const size_t p_width, const size_t p_height )
	{
		VTX_INFO( "Initializing OpenGL {}.{} context", Context::OPENGL_MAJOR_VERSION, Context::OPENGL_MINOR_VERSION );

		assert( p_width > 0 );
		assert( p_height > 0 );

		assert( p_width <= static_cast<size_t>( TypeMax<GLsizei> ) );
		assert( p_height <= static_cast<size_t>( TypeMax<GLsizei> ) );

		_width	= static_cast<uint32_t>( p_width );
		_height = static_cast<uint32_t>( p_height );
	}

	OpenGL::OpenGL( const size_t p_width, const size_t p_height, const Context::HeadlessContextInfo & p_contextInfo ) :
		OpenGL( p_width, p_height )
	{
		// Create EGL/WGL context.
		_glContext.emplace();
		_glContext->init( p_contextInfo );

		// Load OpenGL 4.6 functions.
		// With external loader.
		if ( gladLoadGL( reinterpret_cast<GLADloadfunc>( _glContext->getProcAddress() ) ) == 0 )
		{
			throw GraphicException( "Failed to load OpenGL functions" );
		}

		_initOpenGL();
	}

	OpenGL::OpenGL( const size_t p_width, const size_t p_height, const Context::OpenGLSurface & p_surface ) :
		OpenGL( p_width, p_height )
	{
		_externalContext	  = p_surface;
		_defaultFramebufferId = p_surface.defaultFramebuffer;
		if ( not _externalContext.getProcAddress )
		{
			throw GraphicException( "External OpenGL context has no loader" );
		}

		if ( gladLoadGLUserPtr( &loadExternalProc, &_externalContext.getProcAddress ) == 0 )
		{
			throw GraphicException( "Failed to load OpenGL functions" );
		}

		_initOpenGL();
	}

	void OpenGL::_initOpenGL()
	{
		// Check version.
		if constexpr ( Context::OPENGL_MINOR_VERSION == 6 )
		{
			if ( not GLAD_GL_VERSION_4_6 )
			{
				throw GraphicException( "OpenGL 4.6 or higher is required" );
			}
		}
		else if constexpr ( Context::OPENGL_MINOR_VERSION == 5 )
		{
			if ( not GLAD_GL_VERSION_4_5 )
			{
				throw GraphicException( "OpenGL 4.5 or higher is required" );
			}
		}
		else
		{
			static_assert(
				Context::OPENGL_MAJOR_VERSION == 4
					&& ( Context::OPENGL_MINOR_VERSION == 5 || Context::OPENGL_MINOR_VERSION == 6 ),
				"Unsupported OpenGL version"
			);
		}

		_getOpenglInfos();
		_openglInfos.print();

		constexpr int REQUIRED_SHADER_STORAGE_BUFFER_BINDINGS = 15;
		constexpr int REQUIRED_VERTEX_SHADER_STORAGE_BLOCKS	  = 10;
		if ( _openglInfos.glMaxShaderStorageBufferBindings < REQUIRED_SHADER_STORAGE_BUFFER_BINDINGS )
		{
			throw GraphicException(
				"{} shader storage buffer bindings are required, {} available",
				REQUIRED_SHADER_STORAGE_BUFFER_BINDINGS,
				_openglInfos.glMaxShaderStorageBufferBindings
			);
		}
		if ( _openglInfos.glMaxVertexShaderStorageBlocks < REQUIRED_VERTEX_SHADER_STORAGE_BLOCKS )
		{
			throw GraphicException(
				"{} vertex shader storage blocks are required, {} available",
				REQUIRED_VERTEX_SHADER_STORAGE_BLOCKS,
				_openglInfos.glMaxVertexShaderStorageBlocks
			);
		}

		GLuint cudaInteropProbeBuffer = 0;
		glCreateBuffers( 1, &cudaInteropProbeBuffer );
		const uint32_t cudaInteropProbeData = 0;
		glNamedBufferData(
			cudaInteropProbeBuffer, sizeof( cudaInteropProbeData ), &cudaInteropProbeData, GL_DYNAMIC_DRAW
		);
		_cudaInterop.refreshAvailability( cudaInteropProbeBuffer );
		glDeleteBuffers( 1, &cudaInteropProbeBuffer );

		glEnable( GL_TEXTURE_CUBE_MAP_SEAMLESS );

		// TODO: set from graph.
		// glEnable( GL_CLIP_DISTANCE0 );

		// glEnable( GL_LINE_SMOOTH );
		// glLineWidth( 1.f );
		glDepthFunc( GL_LESS );

		glClearColor( 0.f, 0.f, 0.f, 1.0f );

#if _DEBUG
		glEnable( GL_DEBUG_OUTPUT );
		glEnable( GL_DEBUG_OUTPUT_SYNCHRONOUS );
		glDebugMessageCallback( GL::Debug::_debugMessageCallback, nullptr );
#endif

		_vertexArray.emplace();
	}

	OpenGL::~OpenGL() = default;

	void OpenGL::swap() const noexcept
	try
	{
		if ( _glContext.has_value() )
		{
			_glContext->swapBuffers();
		}
		else if ( _externalContext.swapBuffers )
		{
			_externalContext.swapBuffers();
		}
	}
	catch ( ... )
	{
		VTX_ERROR( "Failed to swap OpenGL buffers" );
	}

	void OpenGL::beginBuild()
	{
		_cudaInterop.clear();

		_resourceTables.clear();
		_framebuffers.invalidate();
		_textures.invalidate();
		_samplers.invalidate();
		_programs.invalidate();
		_buffers.invalidate();
	}

	void OpenGL::endBuild()
	{
		// Remove invalid resources.
		_framebuffers.purge();
		_textures.purge();
		_samplers.purge();
		_programs.purge();
		_buffers.purge();

		GL::Debug::dumpGLError();
	}

	void OpenGL::resize(
		const uint32_t							 p_width,
		const uint32_t							 p_height,
		const Desc::PassList &					 p_passes,
		const Desc::ResourceMap<Desc::Texture> & p_textures
	)
	{
		using namespace Desc;

		assert( p_width > 0 );
		assert( p_height > 0 );

		assert( p_width <= static_cast<size_t>( TypeMax<GLsizei> ) );
		assert( p_height <= static_cast<size_t>( TypeMax<GLsizei> ) );

		_width	= p_width;
		_height = p_height;

		// Resize textures.
		for ( const auto & [ key, texture ] : p_textures )
		{
			if ( std::holds_alternative<Size2DAbsolute>( texture.size ) )
			{
				continue;
			}

			const Size2DAbsolute size = resolveSize( texture.size, _width, _height );
			assert( size.width <= static_cast<uint32_t>( TypeMax<GLsizei> ) );
			assert( size.height <= static_cast<uint32_t>( TypeMax<GLsizei> ) );
			_textures.get( key ).resize( static_cast<GLsizei>( size.width ), static_cast<GLsizei>( size.height ) );
		}

		// Attach textures to framebuffers.
		for ( const auto & pass : p_passes )
		{
			if ( pass->type != E_PASS_TYPE::GRAPHICS )
			{
				continue;
			}

			_attachTexturesToFramebuffer( *pass, p_textures );
		}
	}

	Desc::Handle OpenGL::getOrCreateFramebuffer(
		const Desc::Pass &						 p_pass,
		const Desc::ResourceMap<Desc::Texture> & p_textures,
		const bool								 p_isLast
	)
	{
		using namespace Desc;

		const Key & key = p_pass.name;
		Handle		h	= Desc::NO_HANDLE;

		if ( _framebuffers.validate( key ) )
		{
			h = _framebuffers.handle( key );
		}
		else
		{
			h = _framebuffers.emplace( key );
		}

		if ( p_isLast )
		{
			const bool targetWasUnset	  = _target == NO_HANDLE;
			const bool targetWasDefault	  = _target == _default;
			const bool targetWasOffscreen = _target == _offscreen;

			// Save as offscreen target.
			_offscreen = h;

			// Create a default fbo.
			if ( not _framebuffers.validate( Desc::Key { DEFAULT_FBO } ) )
			{
				_default = _framebuffers.emplace( Desc::Key { DEFAULT_FBO }, _defaultFramebufferId, false );
			}
			else if ( _framebuffers.get( _default ).getId() != _defaultFramebufferId )
			{
				_framebuffers.get( _default ) = GL::Framebuffer( _defaultFramebufferId, false );
			}

			if ( targetWasUnset || targetWasDefault )
			{
				_target = _default;
			}
			else if ( targetWasOffscreen )
			{
				_target = _offscreen;
			}
		}

		_attachTexturesToFramebuffer( p_pass, p_textures );

		return h;
	}

	Desc::Handle OpenGL::getOrCreateTexture( const Desc::Key & p_key, const Desc::Texture & p_text )
	{
		using namespace Desc;

		if ( _textures.validate( p_key, p_text ) )
		{
			return _textures.handle( p_key );
		}

		const Size2DAbsolute size	  = resolveSize( p_text.size, _width, _height );
		const GLPixelFormat	 glFormat = _toGL( p_text.format );

		const Handle h = _textures.emplace(
			p_key,
			p_text,
			static_cast<GLsizei>( size.width ),
			static_cast<GLsizei>( size.height ),
			glFormat.internalFormat,
			_toGL( p_text.target ),
			p_text.external
		);

		if ( not p_text.data.empty() )
		{
			_textures.get( h ).fill( p_text.data.data(), glFormat.uploadFormat, glFormat.uploadType );
		}

		return h;
	}

	Desc::Handle OpenGL::getOrCreateSampler( const Desc::Key & p_key, const Desc::Sampler & p_sampler )
	{
		using namespace Desc;

		if ( _samplers.validate( p_key, p_sampler ) )
		{
			return _samplers.handle( p_key );
		}

		const Handle h = _samplers.emplace(
			p_key,
			p_sampler,
			_toGL( p_sampler.wrapS ),
			_toGL( p_sampler.wrapT ),
			_toGL( p_sampler.minFilter ),
			_toGL( p_sampler.magFilter )

		);

		return h;
	}

	Desc::Handle OpenGL::getOrCreateBuffer( const Desc::Key & p_key, const Desc::Buffer & p_buffer )
	{
		using namespace Desc;

		if ( _buffers.validate( p_key, p_buffer ) )
		{
			return _buffers.handle( p_key );
		}

		if ( p_buffer.values.empty() )
		{
			return _buffers.emplace( p_key, p_buffer );
		}

		const std::vector<std::byte> bytes = Renderer::pack( p_buffer );
		const GLsizei				 size  = static_cast<GLsizei>( bytes.size() );
		assert( size > 0 );

		const Handle hBuffer = _buffers.emplace( p_key, p_buffer );
		GL::Buffer & gl		 = _buffers.get( hBuffer );

		switch ( p_buffer.mutability )
		{
		case E_BUFFER_MUTABILITY::MUTABLE:
		{
			gl.setData( bytes.data(), size, 0, _toGL( p_buffer.frequency ) );
			break;
		}
		case E_BUFFER_MUTABILITY::IMMUTABLE:
		{
			gl.setStorage( bytes.data(), size, _toGLStorageFlags( p_buffer.access, p_buffer.frequency ) );
			break;
		}
		default: break;
		}

		return hBuffer;
	}

	std::optional<Desc::Handle> OpenGL::findProgram( const Desc::Program & p_program )
	{
		if ( not _programs.validate( p_program.name, p_program ) )
		{
			return std::nullopt;
		}

		return _programs.handle( p_program.name );
	}

	Desc::Handle OpenGL::createProgram( const Desc::Program & p_program, Shader::CompiledProgram p_compiled )
	{ return _programs.emplace( p_program.name, p_program, p_program.name, std::move( p_compiled ) ); }

	const std::vector<Shader::Parameter> & OpenGL::programParameters( const Desc::Handle p_program ) const
	{ return _programs.get( p_program ).parameters(); }

	Desc::Handle OpenGL::createResourceTable( std::span<const ParameterBinding::ResolvedParameter> p_parameters )
	{
		ResourceTable table;
		for ( const ParameterBinding::ResolvedParameter & parameter : p_parameters )
		{
			switch ( parameter.kind )
			{
			case Shader::E_PARAMETER_KIND::TEXTURE:
				assert( parameter.sampler );
				table.textures.emplace_back(
					_textures.handle( parameter.resource ), _samplers.handle( *parameter.sampler ), parameter.binding
				);
				break;
			case Shader::E_PARAMETER_KIND::UNIFORM_BUFFER:
				table.buffers.emplace_back(
					_buffers.handle( parameter.resource ), GL_UNIFORM_BUFFER, parameter.binding
				);
				break;
			case Shader::E_PARAMETER_KIND::STORAGE_BUFFER:
				table.buffers.emplace_back(
					_buffers.handle( parameter.resource ), GL_SHADER_STORAGE_BUFFER, parameter.binding
				);
				break;
			default: assert( false ); break;
			}
		}

		_resourceTables.emplace_back( std::move( table ) );

		return static_cast<Desc::Handle>( _resourceTables.size() - 1 );
	}

	void OpenGL::_attachTexturesToFramebuffer(
		const Desc::Pass &						 p_pass,
		const Desc::ResourceMap<Desc::Texture> & p_textures
	)
	{
		using namespace Desc;

		const Key &				key = p_pass.name;
		const GL::Framebuffer & fbo = _framebuffers.get( key );

		// Attach.
		uint colorAttach = 0;
		for ( const auto & output : p_pass.outputs )
		{
			if ( output.type != E_RESOURCE_TYPE::TEXTURE )
			{
				continue;
			}

			const GL::Texture & texture = _textures.get( output.primary );

			const auto it = p_textures.find( output.primary );
			assert( it != p_textures.end() );
			const E_FORMAT format  = it->second.format;
			const bool	   isDepth = _toGL( format ).isDepth;

			if ( isDepth )
			{
				fbo.attachTexture( texture, GL_DEPTH_ATTACHMENT );
			}
			else
			{
				fbo.attachTexture( texture, GL_COLOR_ATTACHMENT0 + colorAttach++ );
			}
		}

		// Set draw buffers.
		fbo.setReadBuffer( GL_NONE );
		if ( colorAttach )
		{
			std::vector<uint32_t> drawBuffers( colorAttach );
			std::iota( drawBuffers.begin(), drawBuffers.end(), GL_COLOR_ATTACHMENT0 );
			fbo.setDrawBuffers( drawBuffers );
		}
		else
		{
			fbo.setDrawBuffers( { GL_NONE } );
		}

		// Check FBO complete.
		assert( fbo.checkStatus() );
	}

	void OpenGL::setBufferData( const Desc::Key & p_key, SpanBytes p_bytes, const size_t p_offset )
	{
		using namespace Desc;

		assert( _buffers.contains( p_key ) );
		assert( p_offset <= static_cast<size_t>( TypeMax<GLsizei> ) );
		assert( p_bytes.size() <= static_cast<size_t>( TypeMax<GLsizei> ) - p_offset );

		const Handle h	  = _buffers.handle( p_key );
		const auto & desc = _buffers.descriptor( p_key );

		if ( ( Util::Enum::hasAnyBit( desc.usage, E_BUFFER_USAGE::UNIFORM | E_BUFFER_USAGE::STORAGE ) )
			 && desc.mutability == E_BUFFER_MUTABILITY::IMMUTABLE )
		{
			_buffers.get( h ).setSub(
				p_bytes.data(), static_cast<GLsizeiptr>( p_bytes.size() ), static_cast<GLintptr>( p_offset )
			);

			return;
		}

		auto & buffer = _buffers.get( h );
		if ( Util::Enum::hasAnyBit( desc.usage, E_BUFFER_USAGE::CUDA_READ | E_BUFFER_USAGE::CUDA_WRITE ) )
		{
			_cudaInterop.unregisterBuffer( p_key );
		}

		buffer.setData(
			p_bytes.data(),
			static_cast<GLsizei>( p_bytes.size() ),
			static_cast<GLintptr>( p_offset ),
			_toGL( desc.frequency )
		);
	}

	std::vector<Desc::InteropBufferMapping> OpenGL::mapInteropBuffers(
		const Desc::E_INTEROP_API  p_api,
		std::span<const Desc::Key> p_keys
	)
	{
		using namespace Desc;

		if ( p_api != E_INTEROP_API::CUDA )
		{
			return {};
		}

		std::vector<InteropBufferMapping> result;
		result.reserve( p_keys.size() );
		std::vector<GL::CudaInterop::BufferRequest> requests;
		requests.reserve( p_keys.size() );

		glFlush();

		for ( const Desc::Key & key : p_keys )
		{
			assert( _buffers.contains( key ) );

			const Handle h	  = _buffers.handle( key );
			const auto & desc = _buffers.descriptor( key );

			assert( Util::Enum::hasAnyBit( desc.usage, E_BUFFER_USAGE::CUDA_READ | E_BUFFER_USAGE::CUDA_WRITE ) );

			requests.push_back( { key, _buffers.get( h ).getId(), desc.usage } );
		}

		try
		{
			result = _cudaInterop.mapBuffers( requests );
		}
		catch ( ... )
		{
			for ( const Desc::Key & cleanupKey : p_keys )
			{
				try
				{
					_cudaInterop.unregisterBuffer( cleanupKey );
				}
				catch ( const std::exception & p_e )
				{
					VTX_ERROR( "Failed to unregister CUDA buffer '{}': {}", cleanupKey, p_e.what() );
				}
				catch ( ... )
				{
					VTX_ERROR( "Failed to unregister CUDA buffer '{}': unknown exception", cleanupKey );
				}
			}
			throw;
		}

		return result;
	}

	void OpenGL::unmapInteropBuffers(
		const Desc::E_INTEROP_API					p_api,
		std::span<const Desc::InteropBufferMapping> p_mappings
	)
	{
		if ( p_api != Desc::E_INTEROP_API::CUDA )
		{
			return;
		}

		for ( const Desc::InteropBufferMapping & mapping : p_mappings )
		{
			_cudaInterop.unmapBuffer( mapping.key );
		}
	}

	void OpenGL::unregisterInteropBuffer( const Desc::E_INTEROP_API p_api, const Desc::Key & p_key )
	{
		if ( p_api != Desc::E_INTEROP_API::CUDA )
		{
			return;
		}

		_cudaInterop.unregisterBuffer( p_key );
	}

	Desc::InteropAvailability OpenGL::interopAvailability( const Desc::E_INTEROP_API p_api ) const
	{
		switch ( p_api )
		{
		case Desc::E_INTEROP_API::CUDA: return _cudaInterop.availability();
		case Desc::E_INTEROP_API::OPTIX: return {};
		default: return {};
		}
	}

	std::vector<std::byte> OpenGL::getTextureData(
		const Desc::Key &			  p_key,
		std::optional<Desc::E_FORMAT> p_format,
		std::optional<size_t>		  p_x,
		std::optional<size_t>		  p_y
	) const
	{
		using namespace Desc;

		const Handle		handle		= _textures.handle( p_key );
		const auto &		textureProp = _textures.descriptor( p_key );
		const GLPixelFormat glFormat	= _toGL( p_format ? *p_format : textureProp.format );
		const auto &		texture		= _textures.get( handle );

		const bool	 single = p_x && p_y;
		const size_t w		= single ? 1 : _width;
		const size_t h		= single ? 1 : _height;

		std::vector<std::byte> data( w * h * glFormat.bytesPerPixel );

		texture.getSubImage(
			0,
			single ? static_cast<GLint>( *p_x ) : 0,
			single ? static_cast<GLint>( *p_y ) : 0,
			static_cast<GLsizei>( w ),
			static_cast<GLsizei>( h ),
			glFormat.uploadFormat,
			glFormat.uploadType,
			static_cast<GLsizei>( data.size() ),
			data.data()
		);

		return data;
	}

	void OpenGL::setTextureData(
		const Desc::Key &	  p_key,
		SpanBytes			  p_bytes,
		std::optional<size_t> p_width,
		std::optional<size_t> p_height
	)
	{
		using namespace Desc;

		const Handle		h			= _textures.handle( p_key );
		const auto &		textureProp = _textures.descriptor( p_key );
		const GLPixelFormat glFormat	= _toGL( textureProp.format );
		auto &				texture		= _textures.get( h );
		const size_t		faceCount	= textureProp.target == E_TEXTURE_TARGET::CUBEMAP ? 6 : 1;

		if ( p_width.has_value() != p_height.has_value() )
		{
			throw GraphicException( "Texture '{}': width and height must be specified together", p_key );
		}

		const size_t width	= p_width.value_or( static_cast<size_t>( texture.getWidth() ) );
		const size_t height = p_height.value_or( static_cast<size_t>( texture.getHeight() ) );
		if ( width == 0 || height == 0 || width > static_cast<size_t>( TypeMax<GLsizei> )
			 || height > static_cast<size_t>( TypeMax<GLsizei> ) )
		{
			throw GraphicException( "Texture '{}': invalid dimensions {}x{}", p_key, width, height );
		}

		const size_t expectedSize = width * height * faceCount * glFormat.bytesPerPixel;
		if ( p_bytes.size() != expectedSize )
		{
			throw GraphicException( "Texture '{}': expected {} bytes, got {}", p_key, expectedSize, p_bytes.size() );
		}
		if ( p_width
			 && ( std::cmp_not_equal( texture.getWidth(), width )
				  || std::cmp_not_equal( texture.getHeight(), height ) ) )
		{
			texture.resize( static_cast<GLsizei>( width ), static_cast<GLsizei>( height ) );
		}

		texture.fill( p_bytes.data(), glFormat.uploadFormat, glFormat.uploadType );
		if ( textureProp.external )
		{
			texture.generateMipmaps();
		}
	}

	void OpenGL::setRenderTarget( const Desc::E_RENDER_TARGET p_target )
	{
		if ( _default == Desc::NO_HANDLE || _offscreen == Desc::NO_HANDLE )
		{
			return;
		}

		_target = p_target == Desc::E_RENDER_TARGET::SCREEN ? _default : _offscreen;
	}

	void OpenGL::setOption( const Desc::E_OPTION p_option, const bool p_value )
	{
		switch ( p_option )
		{
		case Desc::E_OPTION::VSYNC:
			if ( _glContext.has_value() )
			{
				_glContext->setSwapInterval( p_value ? 1 : 0 );
			}
			else if ( _externalContext.setSwapInterval )
			{
				_externalContext.setSwapInterval( p_value ? 1 : 0 );
			}
			break;
		case Desc::E_OPTION::GPU_TIMING: _gpuTiming = p_value; break;
		default: break;
		}
	}

	void OpenGL::syncPassTimer() const
	{
		if ( _gpuTiming && _passTimer == nullptr )
		{
			_passTimer = std::make_unique<GL::PassTimer>();
		}
		else if ( not _gpuTiming && _passTimer != nullptr )
		{
			_passTimer.reset();
		}
	}

	Executor::OpenGL OpenGL::executor() const noexcept { return Executor::OpenGL { *this }; }

	void OpenGL::fillInfos( StructInfos & p_infos ) const
	{
		p_infos.renderer	   = _openglInfos.glRenderer;
		p_infos.cudaAvailable  = _cudaInterop.availability().available();
		p_infos.maxTextureSize = static_cast<size_t>( _openglInfos.glMaxTextureSize );

// NVX_gpu_memory_info
#if ( GL_NVX_gpu_memory_info == 1 )
		if ( _openglInfos.glExtensions[ GL::E_GL_EXTENSIONS::NVX_gpu_memory_info ] )
		{
			int gpuMemoryInfoDedicated, gpuMemoryInfoTotalAvailable, gpuMemoryInfoCurrentAvailable;

			glGetIntegerv( GL_GPU_MEMORY_INFO_DEDICATED_VIDMEM_NVX, &gpuMemoryInfoDedicated );
			glGetIntegerv( GL_GPU_MEMORY_INFO_TOTAL_AVAILABLE_MEMORY_NVX, &gpuMemoryInfoTotalAvailable );
			glGetIntegerv( GL_GPU_MEMORY_INFO_CURRENT_AVAILABLE_VIDMEM_NVX, &gpuMemoryInfoCurrentAvailable );

			p_infos.gpuMemoryInfoDedicated		  = gpuMemoryInfoDedicated * 1000ll;
			p_infos.gpuMemoryInfoTotalAvailable	  = gpuMemoryInfoTotalAvailable * 1000ll;
			p_infos.gpuMemoryInfoCurrentAvailable = gpuMemoryInfoCurrentAvailable * 1000ll;
		}
#endif
#if ( GL_ATI_meminfo == 1 )
		if ( _openglInfos.glExtensions[ GL::E_GL_EXTENSIONS::ATI_meminfo ] )
		{
			// TODO?
			// VBO_FREE_MEMORY_ATI 0x87FB
			// TEXTURE_FREE_MEMORY_ATI 0x87FC
			// RENDERBUFFER_FREE_MEMORY_ATI 0x87FD
		}
#endif
	}

	void OpenGL::_getOpenglInfos()
	{
		_openglInfos.glVendor	= std::string( reinterpret_cast<const char *>( glGetString( GL_VENDOR ) ) );
		_openglInfos.glRenderer = std::string( reinterpret_cast<const char *>( glGetString( GL_RENDERER ) ) );
		_openglInfos.glVersion	= std::string( reinterpret_cast<const char *>( glGetString( GL_VERSION ) ) );
		_openglInfos.glslVersion
			= std::string( reinterpret_cast<const char *>( glGetString( GL_SHADING_LANGUAGE_VERSION ) ) );

		glGetIntegerv( GL_MAX_UNIFORM_BLOCK_SIZE, &_openglInfos.glMaxUniformBlockSize );
		glGetIntegerv( GL_MAX_UNIFORM_BUFFER_BINDINGS, &_openglInfos.glMaxUniformBufferBindings );
		glGetIntegerv( GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &_openglInfos.glMaxShaderStorageBlockSize );
		glGetIntegerv( GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &_openglInfos.glMaxShaderStorageBufferBindings );
		glGetIntegerv( GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS, &_openglInfos.glMaxVertexShaderStorageBlocks );
		glGetIntegerv( GL_MAX_TEXTURE_SIZE, &_openglInfos.glMaxTextureSize );
		glGetIntegeri_v( GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, &_openglInfos.glMaxComputeWorkGroupCount[ 0 ] );
		glGetIntegeri_v( GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, &_openglInfos.glMaxComputeWorkGroupCount[ 1 ] );
		glGetIntegeri_v( GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, &_openglInfos.glMaxComputeWorkGroupCount[ 2 ] );
		glGetIntegeri_v( GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, &_openglInfos.glMaxComputeWorkGroupSize[ 0 ] );
		glGetIntegeri_v( GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, &_openglInfos.glMaxComputeWorkGroupSize[ 1 ] );
		glGetIntegeri_v( GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, &_openglInfos.glMaxComputeWorkGroupSize[ 2 ] );
		glGetIntegerv( GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &_openglInfos.glMaxComputeWorkGroupInvocations );

		// Extensions.
		int32_t numExtensions = 0;
		glGetIntegerv( GL_NUM_EXTENSIONS, &numExtensions );
		for ( int32_t i = 0; i < numExtensions; ++i )
		{
			const char * extension = reinterpret_cast<const char *>( glGetStringi( GL_EXTENSIONS, i ) );
			if ( strcmp( "GL_NVX_gpu_memory_info", extension ) == 0 )
			{
				_openglInfos.glExtensions[ toUnderlying( GL::E_GL_EXTENSIONS::NVX_gpu_memory_info ) ] = true;
			}
			if ( strcmp( "GL_ATI_meminfo", extension ) == 0 )
			{
				_openglInfos.glExtensions[ toUnderlying( GL::E_GL_EXTENSIONS::ATI_meminfo ) ] = true;
			}
		}
	}

} // namespace VTX::Renderer::Context::Backend
