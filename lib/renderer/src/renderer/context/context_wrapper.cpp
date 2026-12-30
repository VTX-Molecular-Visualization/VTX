#include "renderer/context/context_wrapper.hpp"
#include "renderer/context/backend/concept.hpp"
#include "renderer/context/backend/null.hpp"
#include "renderer/context/backend/opengl.hpp"
#include "renderer/context/executor/opengl.hpp"
#include "renderer/context/recorder.hpp"
#include "renderer/shader/slang_compiler.hpp"
#include <map>
#include <optional>
#include <span>
#include <type_traits>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <util/logger.hpp>
#include <util/type_traits.hpp>
#include <utility>
#include <variant>

namespace VTX::Renderer::Context
{
	/**
	 * @brief Available backends.
	 */
	using BackendVariant = std::variant<Backend::Null, Backend::OpenGL>;

	static_assert( Backend::CommandBackend<Backend::OpenGL> );

	/**
	 * @brief Implementation struct.
	 */
	struct ContextWrapper::Impl
	{ /**
	   * @brief Command buffer to fill and execute.
	   */
		CommandBuffer commands;

		/**
		 * @brief Current backend.
		 */
		BackendVariant backend;

		/**
		 * @brief Shader compiler of the current backend.
		 */
		std::unique_ptr<Shader::SlangCompiler> compiler;

		/**
		 * @brief Registered options.
		 */
		std::map<E_OPTION, bool> options;
	};

	// Helpers.
	namespace
	{
		/**
		 * @brief Set the graphic backend.
		 */
		template<Backend::BaseBackend B, typename... Args>
		void _setBackend( BackendVariant & p_backend, Args &&... p_args )
		{
			try
			{
				p_backend.emplace<B>( std::forward<Args>( p_args )... );
			}
			catch ( ... )
			{
				p_backend.emplace<Backend::Null>();
				throw;
			}
		}

		/**
		 * @brief Apply options to a backend.
		 */
		void _applyOptions( BackendVariant & p_backend, const std::map<E_OPTION, bool> & p_options )
		{
			for ( const auto & [ option, value ] : p_options )
			{
				std::visit( [ & ]( auto & p_impl ) { p_impl.setOption( option, value ); }, p_backend );
			}
		}

		/**
		 * @brief Execute a command payload.
		 */
		template<E_COMMAND C, typename Executor>
		void _executePayload(
			const Executor &	  p_executor,
			const CommandBuffer & p_commands,
			const Command &		  p_command
		) noexcept
		{
			using Payload = PayloadT<C>;

			if constexpr ( std::is_empty_v<Payload> )
			{
				static_assert( noexcept( p_executor.execute( Payload {} ) ), "Executor commands must be noexcept." );
				p_executor.execute( Payload {} );
			}
			else
			{
				static_assert(
					noexcept( p_executor.execute( p_commands.getPayload<Payload>( p_command.payloadOffset ) ) ),
					"Executor commands must be noexcept."
				);
				p_executor.execute( p_commands.getPayload<Payload>( p_command.payloadOffset ) );
			}
		}

		/**
		 * @brief Dispatch a command to executor functions.
		 */
		template<typename Executor>
		void _executeCommand(
			const Executor &	  p_executor,
			const CommandBuffer & p_commands,
			const Command &		  p_command
		) noexcept
		{
			static_assert( magic_enum::enum_count<E_COMMAND>() == 10, "Dispatch the new command here." );

			switch ( p_command.type )
			{
			case E_COMMAND::BEGIN_PASS:
				_executePayload<E_COMMAND::BEGIN_PASS>( p_executor, p_commands, p_command );
				break;
			case E_COMMAND::BIND_RESOURCES:
				_executePayload<E_COMMAND::BIND_RESOURCES>( p_executor, p_commands, p_command );
				break;
			case E_COMMAND::DRAW: _executePayload<E_COMMAND::DRAW>( p_executor, p_commands, p_command ); break;
			case E_COMMAND::DRAW_INDEXED:
				_executePayload<E_COMMAND::DRAW_INDEXED>( p_executor, p_commands, p_command );
				break;
			case E_COMMAND::DRAW_INDIRECT:
				_executePayload<E_COMMAND::DRAW_INDIRECT>( p_executor, p_commands, p_command );
				break;
			case E_COMMAND::DRAW_INDEXED_INDIRECT:
				_executePayload<E_COMMAND::DRAW_INDEXED_INDIRECT>( p_executor, p_commands, p_command );
				break;
			case E_COMMAND::DISPATCH: _executePayload<E_COMMAND::DISPATCH>( p_executor, p_commands, p_command ); break;
			case E_COMMAND::DISPATCH_INDIRECT:
				_executePayload<E_COMMAND::DISPATCH_INDIRECT>( p_executor, p_commands, p_command );
				break;
			case E_COMMAND::END_PASS: _executePayload<E_COMMAND::END_PASS>( p_executor, p_commands, p_command ); break;
			case E_COMMAND::PRESENT: _executePayload<E_COMMAND::PRESENT>( p_executor, p_commands, p_command ); break;
			}
		}

		/**
		 * @brief Execute a range of commands.
		 */
		template<typename Executor>
		void _executeRange(
			const Executor &	  p_executor,
			const CommandBuffer & p_commands,
			const CommandRange &  p_range
		) noexcept
		{
			const CommandID end = p_range.first + p_range.count;
			assert( end <= p_commands.commands.size() );

			for ( CommandID commandID = p_range.first; commandID < end; commandID++ )
			{
				_executeCommand( p_executor, p_commands, p_commands.commands[ commandID ] );
			}
		}

		template<bool TIMING, typename Executor>
		void _executePass(
			const Executor &		 p_executor,
			const CommandBuffer &	 p_commands,
			const PassCommandRange & p_pass
		) noexcept
		{
			if constexpr ( TIMING )
			{
				p_executor.beginPassTiming( p_pass.name );
			}
			_executeRange( p_executor, p_commands, p_pass.commands );
			if constexpr ( TIMING )
			{
				p_executor.endPassTiming();
			}
		}

		template<bool TIMING, typename Executor>
		void _executeFrame( const Executor & p_executor, const CommandBuffer & p_commands ) noexcept
		{
			for ( const PassCommandRange & pass : p_commands.passes )
			{
				_executePass<TIMING>( p_executor, p_commands, pass );
			}
		}

		/**
		 * @brief Log the availability of a given interop.
		 */
		void _logInteropAvailability( const E_INTEROP_API p_api, const InteropAvailability & p_availability )
		{
			const std::string_view apiName = Util::Enum::enumName( p_api );

			if ( not p_availability.compiled )
			{
				VTX_TRACE( "{} not shipped", apiName );
			}
			else if ( p_availability.available() )
			{
				VTX_INFO( "{} available", apiName );
			}
			else
			{
				VTX_TRACE( "{} not available", apiName );
			}
		}
	} // namespace

	ContextWrapper::ContextWrapper() : _impl( std::make_unique<Impl>() ) {}

	ContextWrapper::~ContextWrapper() = default;

	void ContextWrapper::setBackend(
		const size_t				p_width,
		const size_t				p_height,
		const HeadlessContextInfo & p_contextInfo,
		const FilePath &			p_shaderDir
	)
	{
		switch ( p_contextInfo.backend )
		{
		case E_BACKEND::OPENGL:
			_setBackend<Backend::OpenGL>( _impl->backend, p_width, p_height, p_contextInfo );
			_applyOptions( _impl->backend, _impl->options );
			break;
		default: _impl->backend.emplace<Backend::Null>(); throw GraphicException( "Unsupported headless backend" );
		}

		_impl->compiler = std::make_unique<Shader::SlangCompiler>( p_shaderDir );

		_logInteropAvailability( E_INTEROP_API::CUDA, interopAvailability( E_INTEROP_API::CUDA ) );
		_logInteropAvailability( E_INTEROP_API::OPTIX, interopAvailability( E_INTEROP_API::OPTIX ) );
	}

	void ContextWrapper::setBackend(
		const size_t				p_width,
		const size_t				p_height,
		const ExternalContextInfo & p_contextInfo,
		const FilePath &			p_shaderDir
	)
	{
		std::visit(
			[ & ]( const auto & p_surface )
			{
				using S = std::remove_cvref_t<decltype( p_surface )>;
				if constexpr ( std::is_same_v<S, OpenGLSurface> )
				{
					_setBackend<Backend::OpenGL>( _impl->backend, p_width, p_height, p_surface );
				}
				else
				{
					static_assert( always_false_t<S>, "Unsupported surface." );
				}
			},
			p_contextInfo.surface
		);
		_applyOptions( _impl->backend, _impl->options );

		_impl->compiler = std::make_unique<Shader::SlangCompiler>( p_shaderDir );

		_logInteropAvailability( E_INTEROP_API::CUDA, interopAvailability( E_INTEROP_API::CUDA ) );
		_logInteropAvailability( E_INTEROP_API::OPTIX, interopAvailability( E_INTEROP_API::OPTIX ) );
	}

	void ContextWrapper::setNullBackend() { _impl->backend.emplace<Backend::Null>(); }

	void ContextWrapper::execute() const noexcept
	{
		assert( not _impl->backend.valueless_by_exception() );

		std::visit(
			[ & ]( const auto & p_backend )
			{
				using B = std::remove_cvref_t<decltype( p_backend )>;
				if constexpr ( Backend::CommandBackend<B> )
				{
					const auto executor = p_backend.executor();
					if ( executor.beginFrameTiming() )
					{
						_executeFrame<true>( executor, _impl->commands );
					}
					else
					{
						_executeFrame<false>( executor, _impl->commands );
					}
				}
			},
			_impl->backend
		);
	}

	void ContextWrapper::build( const Desc::RenderQueue & p_renderQueue, const Desc::Resources & p_resources )
	{
		_impl->commands.clear();

		std::visit(
			[ & ]( auto & p_backend )
			{
				using B = std::remove_cvref_t<decltype( p_backend )>;
				if constexpr ( Backend::CommandBackend<B> )
				{
					assert( _impl->compiler != nullptr );

					// Fill the command buffer with the render queue and resources.
					Recorder<B>( p_backend, *_impl->compiler ).record( p_renderQueue, p_resources, _impl->commands );
				}
			},
			_impl->backend
		);
	}

	void ContextWrapper::compilePrograms( const Desc::PassList & p_passes )
	{
		std::visit(
			[ & ]( auto & p_backend )
			{
				using B = std::remove_cvref_t<decltype( p_backend )>;
				if constexpr ( Backend::CommandBackend<B> )
				{
					assert( _impl->compiler != nullptr );

					Recorder<B>( p_backend, *_impl->compiler ).compilePrograms( p_passes );
				}
			},
			_impl->backend
		);
	}

	void ContextWrapper::resize(
		const uint32_t										 p_width,
		const uint32_t										 p_height,
		const Desc::PassList &								 p_passes,
		const std::unordered_map<Desc::Key, Desc::Texture> & p_textures
	)
	{
		std::visit(
			[ & ]( auto & p_backend ) { p_backend.resize( p_width, p_height, p_passes, p_textures ); }, _impl->backend
		);
	}

	void ContextWrapper::setBuffer( const Desc::Key & p_key, SpanBytes p_bytes, const size_t p_offset )
	{
		if ( p_bytes.empty() )
		{
			return;
		}

		std::visit(
			[ & ]( auto & p_backend ) { p_backend.setBufferData( p_key, p_bytes, p_offset ); }, _impl->backend
		);
	}

	std::vector<InteropBufferMapping> ContextWrapper::mapInteropBuffers(
		const E_INTEROP_API		   p_api,
		std::span<const Desc::Key> p_keys
	)
	{
		return std::visit(
			[ & ]( auto & p_backend ) { return p_backend.mapInteropBuffers( p_api, p_keys ); }, _impl->backend
		);
	}

	void ContextWrapper::unmapInteropBuffers(
		const E_INTEROP_API					  p_api,
		std::span<const InteropBufferMapping> p_mappings
	)
	{
		std::visit( [ & ]( auto & p_backend ) { p_backend.unmapInteropBuffers( p_api, p_mappings ); }, _impl->backend );
	}

	void ContextWrapper::unregisterInteropBuffer( const E_INTEROP_API p_api, const Desc::Key & p_key )
	{
		std::visit( [ & ]( auto & p_backend ) { p_backend.unregisterInteropBuffer( p_api, p_key ); }, _impl->backend );
	}

	InteropAvailability ContextWrapper::interopAvailability( const E_INTEROP_API p_api ) const
	{
		return std::visit(
			[ & ]( auto & p_backend ) { return p_backend.interopAvailability( p_api ); }, _impl->backend
		);
	}

	bool ContextWrapper::isInteropAvailable( const E_INTEROP_API p_api ) const
	{ return interopAvailability( p_api ).available(); }

	std::vector<std::byte> ContextWrapper::getTextureData(
		const Desc::Key &			  p_key,
		std::optional<Desc::E_FORMAT> p_format,
		std::optional<size_t>		  p_x,
		std::optional<size_t>		  p_y
	) const
	{
		return std::visit(
			[ & ]( auto & p_backend ) { return p_backend.getTextureData( p_key, p_format, p_x, p_y ); }, _impl->backend
		);
	}

	void ContextWrapper::setTextureData(
		const Desc::Key &	  p_key,
		SpanBytes			  p_data,
		std::optional<size_t> p_width,
		std::optional<size_t> p_height
	)
	{
		std::visit(
			[ & ]( auto & p_backend ) { p_backend.setTextureData( p_key, p_data, p_width, p_height ); }, _impl->backend
		);
	}

	void ContextWrapper::setRenderTarget( const E_RENDER_TARGET p_target )
	{
		std::visit( [ & ]( auto & p_backend ) { p_backend.setRenderTarget( p_target ); }, _impl->backend );
	}

	void ContextWrapper::setDefaultFramebuffer( const uint32_t p_id )
	{
		if ( auto * const backend = std::get_if<Backend::OpenGL>( &_impl->backend ) )
		{
			backend->setDefaultFramebuffer( p_id );
		}
	}

	void ContextWrapper::setOption( const E_OPTION p_option, const bool p_value )
	{
		_impl->options[ p_option ] = p_value;
		std::visit( [ & ]( auto & p_backend ) { p_backend.setOption( p_option, p_value ); }, _impl->backend );
	}

	void ContextWrapper::fillInfos( StructInfos & p_infos ) const
	{
		std::visit( [ & ]( auto & p_backend ) { p_backend.fillInfos( p_infos ); }, _impl->backend );
	}

	const CommandBuffer & ContextWrapper::commands() const noexcept { return _impl->commands; }

	void ContextWrapper::clear()
	{
		_impl->commands.clear();
		_impl->backend.emplace<Backend::Null>();
		_impl->compiler.reset();
	}
} // namespace VTX::Renderer::Context
