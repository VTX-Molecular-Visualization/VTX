#pragma once

#include "include_opengl.hpp"
#include <type_traits>
#include <utility>

namespace VTX::Renderer::Context::Backend::GL
{
	class VertexArray
	{
	  public:
		VertexArray()
		{
			assert( _id == GL_INVALID_INDEX );

			glCreateVertexArrays( 1, &_id );
		}

		VertexArray( const VertexArray & )			   = delete;
		VertexArray & operator=( const VertexArray & ) = delete;

		VertexArray( VertexArray && p_other ) noexcept : _id( std::exchange( p_other._id, GL_INVALID_INDEX ) ) {}

		VertexArray & operator=( VertexArray && p_other ) noexcept
		{
			if ( this != &p_other )
			{
				destroy();
				_id = std::exchange( p_other._id, GL_INVALID_INDEX );
			}

			return *this;
		}

		~VertexArray() noexcept { destroy(); }

		void destroy() noexcept
		{
			if ( _id != GL_INVALID_INDEX )
			{
				glDeleteVertexArrays( 1, &_id );
				_id = GL_INVALID_INDEX;
			}
		}

		// int drawCalls = 0;

		GLuint getId() const noexcept { return _id; }

		void bind() const noexcept
		{
			assert( glIsVertexArray( _id ) );

			glBindVertexArray( _id );
		}

		static void unbind() noexcept { glBindVertexArray( 0 ); }

		void bindElementBuffer( const Buffer & p_elementBuffer ) const noexcept
		{
			[[maybe_unused]] const GLuint id = p_elementBuffer.getId();

			assert( id != 0 );
			assert( glIsBuffer( id ) );
			assert( glIsVertexArray( _id ) );

			glVertexArrayElementBuffer( _id, p_elementBuffer.getId() );
		}

		void unbindElementBuffer() const noexcept
		{
			assert( glIsVertexArray( _id ) );

			// 2023-07-25: Fail on Intel HD Graphics 520.
			// glVertexArrayElementBuffer( _id, 0 );
		}

		static void drawArrays( const GLenum p_mode, const GLint p_first, const GLsizei p_count ) noexcept
		{ glDrawArrays( p_mode, p_first, p_count ); }

		static void multiDrawArrays(
			const GLenum		  p_mode,
			const GLint * const	  p_first,
			const GLsizei * const p_count,
			const GLsizei		  p_primcount
		) noexcept
		{ glMultiDrawArrays( p_mode, p_first, p_count, p_primcount ); }

		static void multiDrawArraysIndirect(
			const GLenum		 p_mode,
			const GLvoid * const p_indirect,
			const GLsizei		 p_drawCount,
			const GLsizei		 p_stride
		) noexcept
		{ glMultiDrawArraysIndirect( p_mode, p_indirect, p_drawCount, p_stride ); }

		static void multiDrawArraysIndirectCount(
			const GLenum		 p_mode,
			const GLvoid * const p_indirect,
			const GLintptr		 p_drawCountOffset,
			const GLsizei		 p_drawCapacity,
			const GLsizei		 p_stride
		) noexcept
		{ glMultiDrawArraysIndirectCount( p_mode, p_indirect, p_drawCountOffset, p_drawCapacity, p_stride ); }

		static void drawElements(
			const GLenum		 p_mode,
			const GLsizei		 p_count,
			const GLenum		 p_type,
			const GLvoid * const p_offset = nullptr
		) noexcept
		{ glDrawElements( p_mode, p_count, p_type, p_offset ); }

		static void multiDrawElements(
			const GLenum				 p_mode,
			const GLsizei * const		 p_count,
			const GLenum				 p_type,
			const GLvoid * const * const p_offset,
			const GLsizei				 p_primcount
		) noexcept
		{ glMultiDrawElements( p_mode, p_count, p_type, p_offset, p_primcount ); }

		static void multiDrawElementsIndirect(
			const GLenum		 p_mode,
			const GLenum		 p_type,
			const GLvoid * const p_indirect,
			const GLsizei		 p_drawCount,
			const GLsizei		 p_stride
		) noexcept
		{ glMultiDrawElementsIndirect( p_mode, p_type, p_indirect, p_drawCount, p_stride ); }

		static void multiDrawElementsIndirectCount(
			const GLenum		 p_mode,
			const GLenum		 p_type,
			const GLvoid * const p_indirect,
			const GLintptr		 p_drawCountOffset,
			const GLsizei		 p_drawCapacity,
			const GLsizei		 p_stride
		) noexcept
		{ glMultiDrawElementsIndirectCount( p_mode, p_type, p_indirect, p_drawCountOffset, p_drawCapacity, p_stride ); }

		bool hasEbo() const noexcept
		{
			GLint ebo = 0;
			glGetVertexArrayiv( _id, GL_ELEMENT_ARRAY_BUFFER_BINDING, &ebo );
			return ebo != 0;
		}

	  private:
		GLuint _id = GL_INVALID_INDEX;
	};
} // namespace VTX::Renderer::Context::Backend::GL
