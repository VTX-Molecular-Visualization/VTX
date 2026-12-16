#pragma once

#include "renderer/context/backend/gl/debug.hpp"
#include "renderer/shader/compiled_program.hpp"
#include <array>
#include <string>
#include <util/exceptions.hpp>
#include <util/types.hpp>
#include <utility>
#include <vector>

namespace VTX::Renderer::Context::Backend::GL
{
	enum struct ENUM_SHADER_TYPE : uint16_t
	{
		VERTEX	 = GL_VERTEX_SHADER,
		FRAGMENT = GL_FRAGMENT_SHADER,
		COMPUTE	 = GL_COMPUTE_SHADER
	};

	class Program
	{
	  public:
		Program( const std::string & p_name, Shader::CompiledProgram p_compiled ) :
			_parameters( std::move( p_compiled.parameters ) )
		{
			create( p_name );

			try
			{
				for ( const Shader::CompiledEntryPoint & entryPoint : p_compiled.entryPoints )
				{
					const std::string shaderName = p_name + ":" + entryPoint.name;
					attachShader( _compileShader(
						shaderName, _toShaderType( entryPoint.stage ), _toOpenGLBuiltins( entryPoint.code )
					) );
				}

				assert( glIsProgram( _id ) );

				link();
			}
			catch ( ... )
			{
				destroy();
				throw;
			}

			VTX_TRACE( "Program {} created: {}", _id, p_name );
		}

		Program( const Program & )			   = delete;
		Program & operator=( const Program & ) = delete;

		Program( Program && p_other ) noexcept :
			_id( std::exchange( p_other._id, GL_INVALID_INDEX ) ), _name( std::move( p_other._name ) ),
			_parameters( std::move( p_other._parameters ) )
		{
		}

		Program & operator=( Program && p_other ) noexcept
		{
			if ( this != &p_other )
			{
				destroy();
				_id			= std::exchange( p_other._id, GL_INVALID_INDEX );
				_name		= std::move( p_other._name );
				_parameters = std::move( p_other._parameters );
			}

			return *this;
		}

		~Program() { destroy(); }

		void destroy() noexcept
		{
			if ( _id != GL_INVALID_INDEX )
			{
				deleteShaders();
				glDeleteProgram( _id );
				_id = GL_INVALID_INDEX;
			}
		}

		void use() const noexcept { glUseProgram( _id ); }

		const std::vector<Shader::Parameter> & parameters() const noexcept { return _parameters; }

		void create( const std::string & p_name )
		{
			assert( _id == GL_INVALID_INDEX );

			_name = p_name;
			_id	  = glCreateProgram();

			assert( _id != GL_INVALID_INDEX );
		}

		void attachShader( const GLuint p_shaderId ) const
		{
			assert( _id != GL_INVALID_INDEX );

			glAttachShader( _id, p_shaderId );
		}

		void link()
		{
			assert( _id != GL_INVALID_INDEX );

			GLint linked {};
			glLinkProgram( _id );
			glGetProgramiv( _id, GL_LINK_STATUS, &linked );
			if ( linked == GL_FALSE )
			{
				std::string error = "Error linking program: ";
				error += _name;
				error += "\n";
				error += Debug::getProgramErrors( _id );
				destroy();
				throw GraphicException( error );
			}
		}

		void detachShaders() const
		{
			assert( _id != GL_INVALID_INDEX );

			GLint nbShaders = 0;
			glGetProgramiv( _id, GL_ATTACHED_SHADERS, &nbShaders );
			std::vector<GLuint> shaders( nbShaders );
			glGetAttachedShaders( _id, nbShaders, nullptr, shaders.data() );
			for ( const GLuint shader : shaders )
			{
				glDetachShader( _id, shader );
			}
		}

		void deleteShaders() const noexcept
		{
			assert( _id != GL_INVALID_INDEX );
			std::array<GLuint, 8> shaders {};
			while ( true )
			{
				GLsizei count = 0;
				glGetAttachedShaders( _id, static_cast<GLsizei>( shaders.size() ), &count, shaders.data() );
				if ( count == 0 )
				{
					break;
				}
				for ( GLsizei i = 0; i < count; ++i )
				{
					glDetachShader( _id, shaders[ i ] );
					glDeleteShader( shaders[ i ] );
				}
			}
		}

	  private:
		GLuint						   _id = GL_INVALID_INDEX;
		std::string					   _name;
		std::vector<Shader::Parameter> _parameters;

		static GLuint _compileShader(
			const std::string &	   p_name,
			const ENUM_SHADER_TYPE p_type,
			const std::string &	   p_src
		)
		{
			VTX_TRACE( "Creating shader: {}", p_name );

			// VTX_DEBUG( "{}", src );

			const GLuint shaderId	= glCreateShader( static_cast<GLenum>( p_type ) );
			const char * shaderCode = p_src.c_str();
			glShaderSource( shaderId, 1, &shaderCode, nullptr );
			glCompileShader( shaderId );
			GLint compiled {};
			glGetShaderiv( shaderId, GL_COMPILE_STATUS, &compiled );
			if ( compiled == GL_FALSE )
			{
				std::string error = "Error compiling shader: ";
				error += p_name;
				error += "\n";
				error += Debug::getShaderErrors( shaderId );
				glDeleteShader( shaderId );
				throw GraphicException( error );
			}

			assert( glIsShader( shaderId ) );

			VTX_TRACE( "Shader {} created: {}", shaderId, p_name );

			return shaderId;
		}

		static std::string _toOpenGLBuiltins( std::string p_code )
		{
			const size_t version = p_code.find( "#version" );
			if ( version == std::string::npos )
			{
				return p_code;
			}

			const size_t lineEnd = p_code.find( '\n', version );
			if ( lineEnd == std::string::npos )
			{
				return p_code;
			}

			p_code.insert(
				lineEnd + 1,
				"#define gl_VertexIndex gl_VertexID\n"
				"#define gl_InstanceIndex ( gl_InstanceID + gl_BaseInstance )\n"
			);
			return p_code;
		}

		static ENUM_SHADER_TYPE _toShaderType( const Shader::E_STAGE p_stage )
		{
			switch ( p_stage )
			{
			case Shader::E_STAGE::VERTEX: return ENUM_SHADER_TYPE::VERTEX;
			case Shader::E_STAGE::FRAGMENT: return ENUM_SHADER_TYPE::FRAGMENT;
			case Shader::E_STAGE::COMPUTE: return ENUM_SHADER_TYPE::COMPUTE;
			default: throw GraphicException( "Unsupported shader stage" );
			}
		}
	};
} // namespace VTX::Renderer::Context::Backend::GL
