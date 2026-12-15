#include "renderer/context/backend/opengl.hpp"
#include "renderer/binary_buffer.hpp"
#include "renderer/context/backend/gl/debug.hpp"
#include "renderer/context/context_info.hpp"
#include "renderer/context/executor/opengl.hpp"
#include "renderer/context/parameter_binding.hpp"
#include <array>
#include <numeric>
#include <string>
#include <util/constants.hpp>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <util/math.hpp>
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

	constexpr GLenum _toGLShaderTarget( const Desc::E_BUFFER_USAGE p_usage ) noexcept
	{
		using namespace Desc;

		if ( Util::Enum::hasAnyBit( p_usage, E_BUFFER_USAGE::UNIFORM ) )
		{
			return GL_UNIFORM_BUFFER;
		}
		if ( Util::Enum::hasAnyBit( p_usage, E_BUFFER_USAGE::STORAGE ) )
		{
			return GL_SHADER_STORAGE_BUFFER;
		}

		assert( false );
		return GL_INVALID_INDEX;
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

	/**
	 * @brief GL attribute description.
	 */
	struct GLAttrib
	{
		GLenum	 baseType	  = 0;
		uint8_t	 components	  = 0;
		bool	 normalized	  = false;
		uint32_t bytesPerComp = 0;
		uint8_t	 columns	  = 1;
	};

	constexpr GLAttrib toGLAttrib( Desc::E_TYPE p_type ) noexcept
	{
		using namespace Desc;

		switch ( p_type )
		{
		case E_TYPE::FLOAT: return { GL_FLOAT, 1, false, 4, 1 };
		case E_TYPE::INT: return { GL_INT, 1, false, 4, 1 };
		case E_TYPE::UINT: return { GL_UNSIGNED_INT, 1, false, 4, 1 };
		case E_TYPE::BYTE: return { GL_BYTE, 1, false, 1, 1 };
		case E_TYPE::UBYTE: return { GL_UNSIGNED_BYTE, 1, false, 1, 1 };
		case E_TYPE::SHORT: return { GL_SHORT, 1, false, 2, 1 };
		case E_TYPE::USHORT: return { GL_UNSIGNED_SHORT, 1, false, 2, 1 };
		case E_TYPE::BOOL: return { GL_UNSIGNED_BYTE, 1, false, 1, 1 };
		case E_TYPE::VEC2F: return { GL_FLOAT, 2, false, 4, 1 };
		case E_TYPE::VEC3F: return { GL_FLOAT, 3, false, 4, 1 };
		case E_TYPE::VEC4F: return { GL_FLOAT, 4, false, 4, 1 };
		case E_TYPE::VEC2I: return { GL_INT, 2, false, 4, 1 };
		case E_TYPE::VEC2U: return { GL_UNSIGNED_INT, 2, false, 4, 1 };
		case E_TYPE::VEC4U: return { GL_UNSIGNED_INT, 4, false, 4, 1 };
		case E_TYPE::MAT3F: return { GL_FLOAT, 3, false, 4, 3 };
		case E_TYPE::MAT4F: return { GL_FLOAT, 4, false, 4, 4 };
		default: assert( false ); return {};
		}
	}

	uint32_t _toSettingFlags( const std::vector<Desc::E_SETTING> & p_settings )
	{
		uint32_t mask = 0;
		for ( const Desc::E_SETTING setting : p_settings )
		{
			mask |= toUnderlying( setting );
		}
		return mask;
	}

	std::vector<Desc::BufferChunk> _drawChunks(
		const Desc::Geometry &				   p_geometry,
		const std::optional<Desc::BufferChunk> p_chunk
	)
	{
		if ( p_chunk )
		{
			return { *p_chunk };
		}
		if ( p_geometry.chunks.empty() )
		{
			return { 0 };
		}

		return p_geometry.chunks;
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
	OpenGL::OpenGL( const size_t p_width, const size_t p_height, FilePath p_shaderDir ) :
		_shaderPath( std::move( p_shaderDir ) )
	{
		VTX_INFO( "Initializing OpenGL {}.{} context", Context::OPENGL_MAJOR_VERSION, Context::OPENGL_MINOR_VERSION );

		assert( p_width > 0 );
		assert( p_height > 0 );

		assert( p_width <= static_cast<size_t>( TypeMax<GLsizei> ) );
		assert( p_height <= static_cast<size_t>( TypeMax<GLsizei> ) );

		_width	= static_cast<uint32_t>( p_width );
		_height = static_cast<uint32_t>( p_height );
	}

	OpenGL::OpenGL(
		const size_t						 p_width,
		const size_t						 p_height,
		const Context::HeadlessContextInfo & p_contextInfo,
		FilePath							 p_shaderDir

	) : OpenGL( p_width, p_height, std::move( p_shaderDir ) )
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

	OpenGL::OpenGL(
		const size_t				   p_width,
		const size_t				   p_height,
		const Context::OpenGLSurface & p_surface,
		FilePath					   p_shaderDir
	) : OpenGL( p_width, p_height, std::move( p_shaderDir ) )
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

		glViewport( 0, 0, static_cast<GLsizei>( _width ), static_cast<GLsizei>( _height ) );
		glPatchParameteri( GL_PATCH_VERTICES, 4 );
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

	// Create resources, configure, and push commands.
	// No OpenGL objects in this function, only Handles.
	void OpenGL::build(
		const Desc::RenderQueue & p_renderQueue,
		const Desc::Resources &	  p_resources,
		CommandBuffer &			  p_commands
	)
	{
		using namespace Desc;

		_cudaInterop.clear();

		// Mark all resources as invalid.
		_resourceTables.invalidate();
		_framebuffers.invalidate();
		_textures.invalidate();
		_samplers.invalidate();
		_programs.invalidate();
		_buffers.invalidate();
		_vertexArrays.invalidate();

		// Create all resources.
		_getOrCreateQuad();
		_getOrCreateVertexLayout( Desc::Key { EMPTY_VERTEX_ARRAY }, Desc::VertexLayout {} );

		for ( const auto & [ key, texture ] : p_resources.textures )
		{
			_getOrCreateTexture( key, texture );
		}
		for ( const auto & [ key, sampler ] : p_resources.samplers )
		{
			_getOrCreateSampler( key, sampler );
		}
		for ( const auto & [ key, vertexStream ] : p_resources.vertexStreams )
		{
			_getOrCreateVertexLayout( key, vertexStream );
		}
		for ( const auto & [ key, buffer ] : p_resources.buffers )
		{
			if ( buffer.allocation == E_BUFFER_ALLOCATION::CHUNKED )
			{
				_getOrCreateBufferChunk( key, buffer, 0 );
			}
			else
			{
				_getOrCreateBuffer( key, buffer );
			}
		}

		// Global resource table.
		_globalShaderBuffers = _buildGlobalShaderBuffers( p_resources );

		// Foreach pass.
		for ( const Pass * const passPtr : p_renderQueue )
		{
			// CONFIGURATION.
			const Pass & pass		= *passPtr;
			const bool	 isLastPass = ( passPtr == p_renderQueue.back() );
			const PassID passID		= p_commands.beginPass( pass );

			// Create programs.
			for ( const Program & program : pass.programs )
			{
				_getOrCreateProgram( program );
			}

			if ( pass.type == E_PASS_TYPE::GRAPHICS )
			{
				// Resource table, clear each build.
				const Handle	hResourceTable = _getOrCreateResourceTable( pass, p_resources );
				ResourceTable & resourceTable  = _resourceTables.get( hResourceTable );
				resourceTable				   = _buildResourceTableForPass( pass, p_resources );

				// FBO.
				const Handle hFramebuffer = _getOrCreateFramebuffer( pass, p_resources, isLastPass );
				_attachTexturesToFramebuffer( pass, p_resources.textures );

				uint32_t passWidth	= _width;
				uint32_t passHeight = _height;
				for ( const ResourceBinding & output : pass.outputs )
				{
					if ( output.type == E_RESOURCE_TYPE::TEXTURE )
					{
						const GL::Texture & texture = _textures.get( output.primary );
						passWidth					= static_cast<uint32_t>( texture.getWidth() );
						passHeight					= static_cast<uint32_t>( texture.getHeight() );
						break;
					}
				}

				// Push BEGIN_PASS.
				const uint32_t flags			 = _toSettingFlags( pass.settings );
				const Handle   targetFramebuffer = isLastPass ? _target : hFramebuffer;
				const uint32_t targetWidth		 = isLastPass ? _width : passWidth;
				const uint32_t targetHeight		 = isLastPass ? _height : passHeight;

				const PayloadBeginPass pBeginPass { targetFramebuffer, flags, targetWidth, targetHeight };
				p_commands.push<E_COMMAND::BEGIN_PASS>( pBeginPass );

				// Push BIND_RESOURCES.
				const PayloadBindResources pBindResources { hResourceTable };
				p_commands.push<E_COMMAND::BIND_RESOURCES>( pBindResources );

				const auto bindChunkResources = [ & ]( const BufferChunk p_chunk )
				{
					const Handle	hChunkResourceTable = _getOrCreateChunkResourceTable( pass, p_chunk );
					ResourceTable & chunkResourceTable	= _resourceTables.get( hChunkResourceTable );
					chunkResourceTable					= _buildChunkResourceTable( p_resources, p_chunk );

					if ( chunkResourceTable.buffers.empty() )
					{
						return;
					}

					const PayloadBindResources pBindChunkResources { hChunkResourceTable };
					p_commands.push<E_COMMAND::BIND_RESOURCES>( pBindChunkResources );
				};

				bool rebindPassResources = false;

				// Foreach program.
				for ( const Program & program : pass.programs )
				{
					const bool hasDrawCall = program.drawCall.has_value();

					const bool isSlang = Shader::SlangCompiler::isSlang( program.shaders );
					if ( isSlang )
					{
						_pushProgramResources( pass, program, p_resources, p_commands );
						rebindPassResources = true;
					}
					else if ( rebindPassResources )
					{
						p_commands.push<E_COMMAND::BIND_RESOURCES>( pBindResources );
						rebindPassResources = false;
					}

					// Push DRAW.
					const Handle hProgram = _programs.handle( program.name );
					if ( hasDrawCall )
					{
						const DrawCall & drawCall = program.drawCall.value();
						const auto		 it		  = p_resources.geometries.find( drawCall.geometry );
						assert( it != p_resources.geometries.end() );
						const Geometry & geometry = it->second;
						const bool		 indexed  = geometry.indiceBuffer.has_value() && geometry.verticesPerIndex == 0;
						const bool		 indirect = geometry.indirectBuffer.has_value();

						if ( not indirect )
						{
							const DrawCall::Range * rangePtr = std::get_if<DrawCall::Range>( &drawCall.ranges );
							assert( rangePtr );

							for ( const BufferChunk chunk : _drawChunks( geometry, rangePtr->chunk ) )
							{
								const Handle hVao
									= isSlang ? _vertexArrays.handle( Desc::Key { EMPTY_VERTEX_ARRAY } )
											  : _getOrCreateGeometryVertexArray( geometry, p_resources, chunk );
								if ( not isSlang )
								{
									bindChunkResources( chunk );
								}

								if ( indexed )
								{
									PayloadDrawIndexed pDraw { { .program = hProgram, .pipeline = hVao } };
									pDraw.primitive = toUnderlying( drawCall.primitive );
									pDraw.indexBuffer
										= _bufferHandle( geometry.indiceBuffer.value(), p_resources, chunk );
									pDraw.first = rangePtr->first;
									pDraw.count = rangePtr->count;
									p_commands.push<E_COMMAND::DRAW_INDEXED>( pDraw );
								}
								else
								{
									PayloadDraw pDraw { { .program = hProgram, .pipeline = hVao } };
									pDraw.primitive = toUnderlying( drawCall.primitive );
									pDraw.first		= rangePtr->first;
									pDraw.count		= rangePtr->count;
									p_commands.push<E_COMMAND::DRAW>( pDraw );
								}
							}
						}
						else
						{
							const DrawCall::Indirect * indirectPtr
								= std::get_if<DrawCall::Indirect>( &drawCall.ranges );
							assert( indirectPtr );

							for ( const uint32_t chunk : _drawChunks( geometry, indirectPtr->chunk ) )
							{
								const Handle hVao
									= isSlang ? _vertexArrays.handle( Desc::Key { EMPTY_VERTEX_ARRAY } )
											  : _getOrCreateGeometryVertexArray( geometry, p_resources, chunk );
								const Buffer & indirectBufferDesc
									= p_resources.buffers.at( geometry.indirectBuffer.value() );
								if ( not isSlang )
								{
									bindChunkResources( chunk );
								}

								if ( indexed )
								{
									if ( indirectBufferDesc.binding.has_value() && not isSlang )
									{
										PayloadDrawIndexedIndirectReadable pDraw {};
										pDraw.program	= hProgram;
										pDraw.pipeline	= hVao;
										pDraw.primitive = toUnderlying( drawCall.primitive );
										pDraw.indirectBuffer
											= _bufferHandle( geometry.indirectBuffer.value(), p_resources, chunk );
										pDraw.indiceBuffer
											= _bufferHandle( geometry.indiceBuffer.value(), p_resources, chunk );
										assert( indirectBufferDesc.binding.has_value() );
										pDraw.shaderStorageBinding = *indirectBufferDesc.binding;
										pDraw.countOffset		   = DRAW_INDIRECT_COUNT_OFFSET;
										pDraw.commandOffset		   = DRAW_INDIRECT_COMMANDS_OFFSET;
										pDraw.commandStride		   = DRAW_INDEXED_INDIRECT_RECORD_SIZE;
										p_commands.push<E_COMMAND::DRAW_INDEXED_INDIRECT_READABLE>( pDraw );
									}
									else
									{
										PayloadDrawIndexedIndirect pDraw { { .program = hProgram, .pipeline = hVao } };
										pDraw.primitive = toUnderlying( drawCall.primitive );
										pDraw.indirectBuffer
											= _bufferHandle( geometry.indirectBuffer.value(), p_resources, chunk );
										pDraw.indiceBuffer
											= _bufferHandle( geometry.indiceBuffer.value(), p_resources, chunk );
										pDraw.countOffset	= DRAW_INDIRECT_COUNT_OFFSET;
										pDraw.commandOffset = DRAW_INDIRECT_COMMANDS_OFFSET;
										pDraw.commandStride = DRAW_INDEXED_INDIRECT_RECORD_SIZE;
										p_commands.push<E_COMMAND::DRAW_INDEXED_INDIRECT>( pDraw );
									}
								}
								else
								{
									if ( indirectBufferDesc.binding.has_value() && not isSlang )
									{
										PayloadDrawIndirectReadable pDraw {};
										pDraw.program	= hProgram;
										pDraw.pipeline	= hVao;
										pDraw.primitive = toUnderlying( drawCall.primitive );
										pDraw.indirectBuffer
											= _bufferHandle( geometry.indirectBuffer.value(), p_resources, chunk );
										assert( indirectBufferDesc.binding.has_value() );
										pDraw.shaderStorageBinding = *indirectBufferDesc.binding;
										pDraw.countOffset		   = DRAW_INDIRECT_COUNT_OFFSET;
										pDraw.commandOffset		   = DRAW_INDIRECT_COMMANDS_OFFSET;
										pDraw.commandStride		   = DRAW_INDIRECT_RECORD_SIZE;
										p_commands.push<E_COMMAND::DRAW_INDIRECT_READABLE>( pDraw );
									}
									else
									{
										PayloadDrawIndirect pDraw { { .program = hProgram, .pipeline = hVao } };
										pDraw.primitive = toUnderlying( drawCall.primitive );
										pDraw.indirectBuffer
											= _bufferHandle( geometry.indirectBuffer.value(), p_resources, chunk );
										pDraw.countOffset	= DRAW_INDIRECT_COUNT_OFFSET;
										pDraw.commandOffset = DRAW_INDIRECT_COMMANDS_OFFSET;
										pDraw.commandStride = DRAW_INDIRECT_RECORD_SIZE;
										p_commands.push<E_COMMAND::DRAW_INDIRECT>( pDraw );
									}
								}
							}
						}
					}
					else
					{
						// Fullscreen quad draw.
						PayloadDraw pDraw { { .program	= hProgram,
											  .pipeline = _vertexArrays.handle( Desc::Key { QUAD } ) } };
						pDraw.primitive = static_cast<uint32_t>( toUnderlying( E_PRIMITIVE::TRIANGLE_STRIP ) );
						pDraw.first		= 0;
						pDraw.count		= 4;
						p_commands.push<E_COMMAND::DRAW>( pDraw );
					}
				}

				// Push END_PASS.
				const PayloadEndPass pEndPass { hFramebuffer, flags };
				p_commands.push<E_COMMAND::END_PASS>( pEndPass );

				if ( isLastPass )
				{
					p_commands.push<E_COMMAND::PRESENT>();
				}
			}
			else if ( pass.type == E_PASS_TYPE::COMPUTE )
			{
				// Resource table, clear each build.
				const Handle	hResourceTable = _getOrCreateResourceTable( pass, p_resources );
				ResourceTable & resourceTable  = _resourceTables.get( hResourceTable );
				resourceTable				   = _buildResourceTableForPass( pass, p_resources );

				const PayloadBindResources pBindResources { hResourceTable };
				p_commands.push<E_COMMAND::BIND_RESOURCES>( pBindResources );

				for ( const Program & program : pass.programs )
				{
					if ( Shader::SlangCompiler::isSlang( program.shaders ) )
					{
						_pushProgramResources( pass, program, p_resources, p_commands );
					}

					const Handle hProgram = _programs.handle( program.name );

					if ( program.dispatch )
					{
						PayloadDispatch pDispatch { { .program = hProgram } };
						pDispatch.barriers = toUnderlying( program.dispatch->barriers );
						pDispatch.groupX   = program.dispatch->groupX;
						pDispatch.groupY   = program.dispatch->groupY;
						pDispatch.groupZ   = program.dispatch->groupZ;
						p_commands.push<E_COMMAND::DISPATCH>( pDispatch );
					}
					else if ( program.dispatchIndirect )
					{
						PayloadDispatchIndirect pDispatch { { .program = hProgram } };
						pDispatch.barriers		 = toUnderlying( program.dispatchIndirect->barriers );
						pDispatch.indirectBuffer = _buffers.handle( program.dispatchIndirect->indirectBuffer );
						pDispatch.offset		 = program.dispatchIndirect->offset;
						p_commands.push<E_COMMAND::DISPATCH_INDIRECT>( pDispatch );
					}
				}
			}
			else if ( pass.type == E_PASS_TYPE::EXTERNAL )
			{
				p_commands.push<E_COMMAND::EXTERNAL>( PayloadExternal {} );
			}

			p_commands.endPass( passID );
		}

		// Purge invalid resources.
		_resourceTables.purge();
		_framebuffers.purge();
		_textures.purge();
		_samplers.purge();
		_programs.purge();
		_buffers.purge();
		_vertexArrays.purge();

		// Dump errors.
		GL::Debug::dumpGLError();

		// GLOBAL BINDINGS: done once at startup.
		for ( auto & bufferBinding : _globalShaderBuffers )
		{
			_buffers.get( bufferBinding.buffer )
				.bind( _toGLShaderTarget( bufferBinding.usage ), bufferBinding.binding );
		}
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

		glViewport( 0, 0, static_cast<GLsizei>( _width ), static_cast<GLsizei>( _height ) );

		for ( const auto & [ key, tex ] : p_textures )
		{
			const Size2D & size = tex.size;

			// Do not resize absolute sized textures.
			if ( std::get_if<Size2DAbsolute>( &size ) )
			{
				continue;
			}

			uint32_t texWidth  = p_width;
			uint32_t texHeight = p_height;

			if ( const auto * sizePtr = std::get_if<Size2DRelative>( &tex.size ) )
			{
				texWidth  = static_cast<uint32_t>( static_cast<float>( _width ) * sizePtr->width );
				texHeight = static_cast<uint32_t>( static_cast<float>( _height ) * sizePtr->height );
				texWidth  = Util::Math::max( 1u, texWidth );
				texHeight = Util::Math::max( 1u, texHeight );
			}

			assert( texWidth <= static_cast<uint32_t>( TypeMax<GLsizei> ) );
			assert( texHeight <= static_cast<uint32_t>( TypeMax<GLsizei> ) );
			_textures.get( key ).resize( static_cast<GLsizei>( texWidth ), static_cast<GLsizei>( texHeight ) );
		}

		for ( const auto & pass : p_passes )
		{
			if ( pass->type != E_PASS_TYPE::GRAPHICS )
			{
				continue;
			}

			_attachTexturesToFramebuffer( *pass, p_textures );
		}
	}

	Desc::Handle OpenGL::_getOrCreateFramebuffer(
		const Desc::Pass & p_pass,
		const Desc::Resources &,
		const bool p_isLast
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

		return h;
	}

	Desc::Handle OpenGL::_getOrCreateResourceTable( const Desc::Pass & p_pass, const Desc::Resources & )
	{
		using namespace Desc;

		const Key & key = p_pass.name;

		if ( _resourceTables.validate( key ) )
		{
			return _resourceTables.handle( key );
		}

		const Handle h = _resourceTables.emplace( key );

		return h;
	}

	Desc::Handle OpenGL::_getOrCreateChunkResourceTable( const Desc::Pass & p_pass, const Desc::BufferChunk p_chunk )
	{
		using namespace Desc;

		const Key key = p_pass.name + ".Chunk." + std::to_string( p_chunk );

		if ( _resourceTables.validate( key ) )
		{
			return _resourceTables.handle( key );
		}

		const Handle h = _resourceTables.emplace( key );

		return h;
	}

	Desc::Handle OpenGL::_getOrCreateProgramResourceTable( const Desc::Pass & p_pass, const Desc::Program & p_program )
	{
		using namespace Desc;

		const Key key = p_pass.name + ".Program." + p_program.name;

		if ( _resourceTables.validate( key ) )
		{
			return _resourceTables.handle( key );
		}

		const Handle h = _resourceTables.emplace( key );

		return h;
	}

	void OpenGL::_pushProgramResources(
		const Desc::Pass &		p_pass,
		const Desc::Program &	p_program,
		const Desc::Resources & p_resources,
		CommandBuffer &			p_commands
	)
	{
		const Desc::Handle hResourceTable = _getOrCreateProgramResourceTable( p_pass, p_program );
		ResourceTable &	   resourceTable  = _resourceTables.get( hResourceTable );
		resourceTable					  = _buildResourceTableForProgram( p_pass, p_program, p_resources );

		const PayloadBindResources pBindResources { hResourceTable };
		p_commands.push<E_COMMAND::BIND_RESOURCES>( pBindResources );
	}

	Desc::Handle OpenGL::_getOrCreateTexture( const Desc::Key & p_key, const Desc::Texture & p_text )
	{
		using namespace Desc;

		if ( _textures.validate( p_key, p_text ) )
		{
			return _textures.handle( p_key );
		}

		uint32_t width	= _width;
		uint32_t height = _height;

		if ( const auto * sizePtr = std::get_if<Size2DAbsolute>( &p_text.size ) )
		{
			width  = sizePtr->width;
			height = sizePtr->height;
		}
		else if ( const auto * sizePtr = std::get_if<Size2DRelative>( &p_text.size ) )
		{
			width  = static_cast<uint32_t>( static_cast<float>( _width ) * sizePtr->width );
			height = static_cast<uint32_t>( static_cast<float>( _height ) * sizePtr->height );
			width  = Util::Math::max( 1u, width );
			height = Util::Math::max( 1u, height );
		}

		const GLPixelFormat glFormat = _toGL( p_text.format );

		const Handle h = _textures.emplace(
			p_key,
			p_text,
			static_cast<GLsizei>( width ),
			static_cast<GLsizei>( height ),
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

	Desc::Handle OpenGL::_getOrCreateSampler( const Desc::Key & p_key, const Desc::Sampler & p_sampler )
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

	Desc::Handle OpenGL::_getOrCreateVertexLayout( const Desc::Key & p_key, const Desc::VertexLayout & p_vertexStream )
	{
		using namespace Desc;

		if ( _vertexArrays.validate( p_key, p_vertexStream ) )
		{
			return _vertexArrays.handle( p_key );
		}

		const Handle h = _vertexArrays.emplace( p_key, p_vertexStream );

		const auto & vao = _vertexArrays.get( h );
		vao.bind();
		GLuint location = 0;
		for ( const auto & a : p_vertexStream.attributes )
		{
			const GLAttrib ga = toGLAttrib( a.type );

			for ( uint8_t col = 0; col < ga.columns; ++col )
			{
				const GLuint attribIndex  = location;
				const GLuint bindingIndex = location; // planar : 1 binding per attribute
				const GLuint relOffset	  = static_cast<GLuint>( col * ga.components * ga.bytesPerComp );

				vao.enableAttribute( attribIndex );
				vao.setAttributeFormat(
					attribIndex, ga.components, ga.baseType, relOffset, ga.normalized ? GL_TRUE : GL_FALSE
				);
				vao.setAttributeBinding( attribIndex, bindingIndex );

				++location;
			}
		}
		vao.unbind();

		return h;
	}

	Desc::Key OpenGL::_vertexArrayChunkKey( const Desc::Key & p_key, const Desc::BufferChunk p_chunk )
	{
		if ( p_chunk == 0 )
		{
			return p_key;
		}

		return p_key + ".Chunk." + std::to_string( p_chunk );
	}

	Desc::Handle OpenGL::_getOrCreateGeometryVertexArray(
		const Desc::Geometry &	p_geometry,
		const Desc::Resources & p_resources,
		const Desc::BufferChunk p_chunk
	)
	{
		const Desc::Key vaoKey = _vertexArrayChunkKey( p_geometry.vertexLayout, p_chunk );
		const auto		it	   = p_resources.vertexStreams.find( p_geometry.vertexLayout );
		assert( it != p_resources.vertexStreams.end() );
		const Desc::VertexLayout & layout = it->second;

		const Desc::Handle hVao = _getOrCreateVertexLayout( vaoKey, layout );
		_bindGeometryToVao( vaoKey, p_geometry, p_resources, p_chunk );

		return hVao;
	}

	Desc::Handle OpenGL::_getOrCreateBuffer( const Desc::Key & p_key, const Desc::Buffer & p_buffer )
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

	Desc::Key OpenGL::_bufferChunkKey( const Desc::Key & p_key, const Desc::BufferChunk p_chunk )
	{
		if ( p_chunk == 0 )
		{
			return p_key;
		}

		return p_key + ".Chunk." + std::to_string( p_chunk );
	}

	Desc::Handle OpenGL::_bufferHandle(
		const Desc::Key &		p_key,
		const Desc::Resources & p_resources,
		const Desc::BufferChunk p_chunk
	)
	{
		const auto it = p_resources.buffers.find( p_key );
		assert( it != p_resources.buffers.end() );

		if ( it->second.allocation == Desc::E_BUFFER_ALLOCATION::CHUNKED )
		{
			return _getOrCreateBufferChunk( p_key, it->second, p_chunk );
		}

		return _buffers.handle( p_key );
	}

	Desc::Key OpenGL::_physicalBufferKey( const Desc::BufferRef & p_ref )
	{
		assert( _buffers.contains( p_ref.key ) );

		const Desc::Buffer & desc = _buffers.descriptor( p_ref.key );
		if ( desc.allocation == Desc::E_BUFFER_ALLOCATION::CHUNKED )
		{
			const uint32_t	chunk	 = p_ref.chunk.value_or( 0 );
			const Desc::Key chunkKey = _bufferChunkKey( p_ref.key, chunk );

			_getOrCreateBufferChunk( p_ref.key, desc, chunk );

			return chunkKey;
		}

		assert( not p_ref.chunk );
		return p_ref.key;
	}

	Desc::Handle OpenGL::_getOrCreateBufferChunk(
		const Desc::Key &		p_key,
		const Desc::Buffer &	p_buffer,
		const Desc::BufferChunk p_chunk
	)
	{
		assert( p_buffer.allocation == Desc::E_BUFFER_ALLOCATION::CHUNKED );

		Desc::Buffer chunkDesc = p_buffer;
		chunkDesc.name		   = _bufferChunkKey( p_key, p_chunk );

		return _getOrCreateBuffer( chunkDesc.name, chunkDesc );
	}

	Desc::Handle OpenGL::_getOrCreateProgram( const Desc::Program & p_program )
	{
		using namespace Desc;

		// Create shader buffer if uniforms.
		const std::optional<Buffer> uniformBuffer = ParameterBinding::programUniformBuffer( p_program );
		if ( uniformBuffer )
		{
			_getOrCreateBuffer( uniformBuffer->name, *uniformBuffer );
		}

		const Key & key = p_program.name;

		if ( _programs.validate( key, p_program ) )
		{
			return _programs.handle( key );
		}

		if ( not Shader::SlangCompiler::isSlang( p_program.shaders ) )
		{
			return _programs.emplace( key, p_program, p_program.name, _shaderPath, p_program.shaders );
		}

		const std::vector<FilePath> & paths = std::get<std::vector<FilePath>>( p_program.shaders );
		if ( paths.size() != 1 )
		{
			throw GraphicException( "Slang program '{}' must have exactly one shader file", p_program.name );
		}

		Shader::CompiledProgram compiled
			= _getOrCreateSlangCompiler().compile( _shaderPath / paths.front(), Shader::E_TARGET::GLSL );
		ParameterBinding::checkProgramUniforms( p_program, compiled.parameters );

		return _programs.emplace( key, p_program, p_program.name, std::move( compiled ) );
	}

	const Shader::SlangCompiler & OpenGL::_getOrCreateSlangCompiler()
	{
		if ( not _slangCompiler )
		{
			_slangCompiler = std::make_unique<Shader::SlangCompiler>( _shaderPath );
		}

		return *_slangCompiler;
	}

	OpenGL::GlobalShaderBuffers OpenGL::_buildGlobalShaderBuffers( const Desc::Resources & p_resources )
	{
		using namespace Desc;

		OpenGL::GlobalShaderBuffers gsb;

		for ( const auto & [ key, buffer ] : p_resources.buffers )
		{
			if ( not buffer.binding || buffer.allocation == E_BUFFER_ALLOCATION::CHUNKED )
			{
				continue;
			}

			assert( Util::Enum::hasAnyBit( buffer.usage, E_BUFFER_USAGE::UNIFORM | E_BUFFER_USAGE::STORAGE ) );
			assert( buffer.binding );

			const Handle hBuf = _buffers.handle( key );
			gsb.emplace_back( hBuf, buffer.usage, *buffer.binding );
		}

		return gsb;
	}

	OpenGL::ResourceTable OpenGL::_buildResourceTableForPass(
		const Desc::Pass &		p_pass,
		const Desc::Resources & p_resources
	)
	{
		using namespace Desc;

		OpenGL::ResourceTable rt;
		rt.buffers = _globalShaderBuffers;

		// It's better to not use the same binding/unit several times in different contexts.
		Binding b = 0;

		// For each input.
		for ( const auto & input : p_pass.inputs )
		{
			switch ( input.type )
			{
			case E_RESOURCE_TYPE::TEXTURE:
			{
				if ( not input.secondary )
				{
					throw GraphicException( "Texture input requires a sampler" );
				}
				const Handle hTex  = _textures.handle( input.primary );
				const Handle hSamp = _samplers.handle( *input.secondary );
				rt.textures.emplace_back( hTex, hSamp, b++ );
				break;
			}
			case E_RESOURCE_TYPE::BUFFER:
			{
				const Handle hBuf = _buffers.handle( input.primary );
				const auto	 it	  = p_resources.buffers.find( input.primary );
				assert( it != p_resources.buffers.end() );
				const Buffer & buffer  = it->second;
				const Binding  binding = buffer.binding ? *buffer.binding : b++;
				rt.buffers.emplace_back( hBuf, buffer.usage, binding );
				break;
			}
			default: break;
			}
		}

		// For each program check if shader buffer exists.
		for ( const auto & program : p_pass.programs )
		{
			const Key & key = program.name;
			if ( _buffers.contains( key ) )
			{
				const Handle hBuf = _buffers.handle( key );
				rt.buffers.emplace_back( hBuf, E_BUFFER_USAGE::UNIFORM, b++ );
			}
		}

		b = 0;
		// For each output.
		for ( const auto & output : p_pass.outputs )
		{
			switch ( output.type )
			{
			case E_RESOURCE_TYPE::BUFFER:
			{
				const Handle hBuf = _buffers.handle( output.primary );
				const auto	 it	  = p_resources.buffers.find( output.primary );
				assert( it != p_resources.buffers.end() );
				const Buffer & buffer  = it->second;
				const Binding  binding = buffer.binding ? *buffer.binding : b++;
				rt.buffers.emplace_back( hBuf, buffer.usage, binding );

				break;
			}
			default: break;
			}
		}

		return rt;
	}

	OpenGL::ResourceTable OpenGL::_buildResourceTableForProgram(
		const Desc::Pass &		p_pass,
		const Desc::Program &	p_program,
		const Desc::Resources & p_resources
	)
	{
		using namespace Desc;

		OpenGL::ResourceTable rt;

		const GL::Program & glProgram = _programs.get( _programs.handle( p_program.name ) );
		for ( const Shader::Parameter & parameter : glProgram.parameters() )
		{
			if ( parameter.kind == Shader::E_PARAMETER_KIND::TEXTURE )
			{
				const ResourceBinding * const input
					= ParameterBinding::findBinding( p_pass.inputs, E_RESOURCE_TYPE::TEXTURE, parameter.name );
				if ( input == nullptr )
				{
					throw GraphicException( "No texture input of pass '{}' is bound to parameter '{}' of program '{}'",
											p_pass.name,
											parameter.name,
											p_program.name );
				}

				assert( input->secondary );
				rt.textures.emplace_back(
					_textures.handle( input->primary ), _samplers.handle( *input->secondary ), parameter.binding
				);
				continue;
			}

			const std::optional<Key> bufferKey
				= ParameterBinding::findBufferKey( p_pass, p_program, p_resources, parameter.name );
			if ( not bufferKey )
			{
				throw GraphicException(
					"No buffer is bound to parameter '{}' of program '{}'", parameter.name, p_program.name
				);
			}

			const auto it = p_resources.buffers.find( *bufferKey );
			if ( it != p_resources.buffers.end() && it->second.allocation == E_BUFFER_ALLOCATION::CHUNKED )
			{
				throw GraphicException( "Chunked buffer '{}' is not supported yet for parameter '{}' of program '{}'",
										*bufferKey,
										parameter.name,
										p_program.name );
			}

			const E_BUFFER_USAGE usage = parameter.kind == Shader::E_PARAMETER_KIND::UNIFORM_BUFFER
											 ? E_BUFFER_USAGE::UNIFORM
											 : E_BUFFER_USAGE::STORAGE;
			rt.buffers.emplace_back( _buffers.handle( *bufferKey ), usage, parameter.binding );
		}

		return rt;
	}

	OpenGL::ResourceTable OpenGL::_buildChunkResourceTable(
		const Desc::Resources & p_resources,
		const Desc::BufferChunk p_chunk
	)
	{
		using namespace Desc;

		OpenGL::ResourceTable rt;

		for ( const auto & [ key, buffer ] : p_resources.buffers )
		{
			if ( buffer.allocation != E_BUFFER_ALLOCATION::CHUNKED || not buffer.binding )
			{
				continue;
			}
			if ( Util::Enum::hasAnyBit( buffer.usage, E_BUFFER_USAGE::INDIRECT ) )
			{
				continue;
			}

			assert( Util::Enum::hasAnyBit( buffer.usage, E_BUFFER_USAGE::UNIFORM | E_BUFFER_USAGE::STORAGE ) );

			const Handle hBuf = _bufferHandle( key, p_resources, p_chunk );
			rt.buffers.emplace_back( hBuf, buffer.usage, *buffer.binding );
		}

		return rt;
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

	void OpenGL::_bindGeometryToVao(
		const Desc::Key &		p_vaoKey,
		const Desc::Geometry &	p_geo,
		const Desc::Resources & p_resources,
		const Desc::BufferChunk p_chunk
	)
	{
		using namespace Desc;

		const Key & kVao = p_geo.vertexLayout;
		const auto	it	 = p_resources.vertexStreams.find( kVao );
		assert( it != p_resources.vertexStreams.end() );
		const VertexLayout & layout = it->second;
		const auto &		 vao	= _vertexArrays.get( p_vaoKey );

		vao.bind();

		GLuint location = 0;

		for ( const auto & a : layout.attributes )
		{
			const GLAttrib	   ga		 = toGLAttrib( a.type );
			const Key		   bufferKey = a.name;
			const Handle	   hBuffer	 = _bufferHandle( bufferKey, p_resources, p_chunk );
			const GL::Buffer & vbo		 = _buffers.get( hBuffer );

			const GLsizei stride = static_cast<GLsizei>( Desc::sizeOf( a.type ) );
			for ( uint8_t col = 0; col < ga.columns; ++col )
			{
				const GLuint bindingIndex = location;
				vao.setVertexBuffer( bindingIndex, vbo, 0, stride );
				++location;
			}
		}

		vao.unbind();
	}

	Desc::Handle OpenGL::_getOrCreateQuad()
	{
		using namespace Desc;

		const Key	 quadLayoutKey { QUAD };
		VertexLayout quadLayout;
		quadLayout.attributes = { VertexAttribute { Key { QUAD_VBO }, E_TYPE::VEC2F } };

		const Key quadVboKey { QUAD_VBO };
		Buffer	  quadVboDesc;
		quadVboDesc.name	  = quadVboKey;
		quadVboDesc.usage	  = E_BUFFER_USAGE::VERTEX;
		quadVboDesc.frequency = E_UPDATE_FREQUENCY::STATIC;

		if ( _vertexArrays.validate( quadLayoutKey, quadLayout ) && _buffers.validate( quadVboKey, quadVboDesc ) )
		{
			return _vertexArrays.handle( quadLayoutKey );
		}

		const auto quad = std::to_array<Vec2f>(
			{ Vec2f { -1.f, 1.f }, Vec2f { -1.f, -1.f }, Vec2f { 1.f, 1.f }, Vec2f { 1.f, -1.f } }
		);

		Geometry quadGeo;
		quadGeo.vertexLayout = quadLayoutKey;
		quadGeo.indiceBuffer = std::nullopt;

		const Handle h = _getOrCreateVertexLayout( quadLayoutKey, quadLayout );
		_getOrCreateBuffer( quadVboKey, quadVboDesc );

		Resources fakeRes;
		fakeRes.vertexStreams.emplace( quadLayoutKey, quadLayout );
		fakeRes.buffers.emplace( quadVboKey, quadVboDesc );
		fakeRes.geometries.emplace( quadLayoutKey, quadGeo );

		_bindGeometryToVao( quadLayoutKey, quadGeo, fakeRes, 0 );

		_buffers.get( quadVboKey ).setStorage( quad.data(), static_cast<GLsizei>( sizeof( quad ) ) );

		return h;
	}

	void OpenGL::_setBufferData( const Desc::Key & p_key, SpanBytes p_bytes, const size_t p_offset )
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

	void OpenGL::setBufferData( const Desc::BufferRef & p_ref, SpanBytes p_bytes, const size_t p_offset )
	{ _setBufferData( _physicalBufferKey( p_ref ), p_bytes, p_offset ); }

	bool OpenGL::ensureBufferChunk( const Desc::BufferRef & p_ref )
	{
		using namespace Desc;

		if ( not p_ref.chunk )
		{
			return false;
		}

		const Key chunkKey = _bufferChunkKey( p_ref.key, *p_ref.chunk );
		if ( _buffers.contains( chunkKey ) )
		{
			return false;
		}

		assert( _buffers.contains( p_ref.key ) );
		const Buffer & desc = _buffers.descriptor( p_ref.key );
		assert( desc.allocation == E_BUFFER_ALLOCATION::CHUNKED );

		_getOrCreateBufferChunk( p_ref.key, desc, *p_ref.chunk );

		return true;
	}

	bool OpenGL::releaseBufferChunk( const Desc::BufferRef & p_ref )
	{
		if ( not p_ref.chunk || *p_ref.chunk == 0 )
		{
			return false;
		}

		const Desc::Key chunkKey = _bufferChunkKey( p_ref.key, *p_ref.chunk );
		if ( not _buffers.contains( chunkKey ) )
		{
			return false;
		}

		_cudaInterop.unregisterBuffer( chunkKey );
		_buffers.erase( chunkKey );

		const Desc::Key chunkSuffix = _vertexArrayChunkKey( "", *p_ref.chunk );
		for ( const Desc::Key & vertexArrayKey : _vertexArrays.keys() )
		{
			if ( vertexArrayKey.size() >= chunkSuffix.size() && vertexArrayKey.ends_with( chunkSuffix ) )
			{
				_vertexArrays.erase( vertexArrayKey );
			}
		}

		return true;
	}

	Desc::InteropBufferMapping OpenGL::mapInteropBuffer(
		const Desc::E_INTEROP_API p_api,
		const Desc::BufferRef &	  p_ref
	)
	{
		auto refs	  = std::to_array<Desc::BufferRef>( { p_ref } );
		auto mappings = mapInteropBuffers( p_api, refs );
		if ( mappings.empty() )
		{
			throw GraphicException( "Could not map interop buffer '{}'", p_ref.key );
		}
		assert( mappings.size() == 1 );

		return std::move( mappings.front() );
	}

	std::vector<Desc::InteropBufferMapping> OpenGL::_mapPhysicalInteropBuffers(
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
		std::vector<Interop::OpenGLCudaInterop::BufferRequest> requests;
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

	std::vector<Desc::InteropBufferMapping> OpenGL::mapInteropBuffers(
		const Desc::E_INTEROP_API		 p_api,
		std::span<const Desc::BufferRef> p_refs
	)
	{
		if ( p_api != Desc::E_INTEROP_API::CUDA )
		{
			return {};
		}

		std::vector<Desc::Key> keys;
		keys.reserve( p_refs.size() );

		for ( const Desc::BufferRef & ref : p_refs )
		{
			keys.emplace_back( _physicalBufferKey( ref ) );
		}

		return _mapPhysicalInteropBuffers( p_api, std::span<const Desc::Key> { keys.data(), keys.size() } );
	}

	void OpenGL::unmapInteropBuffer( const Desc::E_INTEROP_API p_api, const Desc::InteropBufferMapping & p_mapping )
	{
		auto mappings = std::to_array<Desc::InteropBufferMapping>( { p_mapping } );
		unmapInteropBuffers( p_api, mappings );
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

	void OpenGL::unregisterInteropBuffer( const Desc::E_INTEROP_API p_api, const Desc::BufferRef & p_ref )
	{
		if ( p_api != Desc::E_INTEROP_API::CUDA )
		{
			return;
		}

		_cudaInterop.unregisterBuffer( _physicalBufferKey( p_ref ) );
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

	// Old way: reading framebuffer. New way: read from texture directly.
	/*
	std::vector<std::byte> OpenGL::snapshot() const
	{
		std::vector<std::byte> data( _width * _height * 4 );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, 0 );
		glReadBuffer( GL_BACK );
		glReadPixels( 0, 0, _width, _height, GL_RGBA, GL_UNSIGNED_BYTE, data.data() );

		return data;
	}
	*/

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
		glGetIntegerv( GL_MAX_PATCH_VERTICES, &_openglInfos.glMaxPatchVertices );
		glGetIntegerv( GL_MAX_TESS_GEN_LEVEL, &_openglInfos.glMaxTessGenLevel );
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
