#include "renderer/shader/slang_compiler.hpp"
#include <array>
#include <slang-com-ptr.h>
#include <slang.h>
#include <util/exceptions.hpp>

namespace VTX::Renderer::Shader
{
	// pImpl.
	struct SlangCompiler::Impl
	{
		// Slang global session.
		Slang::ComPtr<slang::IGlobalSession> globalSession;
		// Search path for Slang to find included files.
		std::string searchPath;
	};

	// Helper functions to convert Slang types to VTX types.
	namespace
	{
		std::string _toString( slang::IBlob * const p_blob )
		{
			if ( p_blob == nullptr )
			{
				return {};
			}

			return std::string( static_cast<const char *>( p_blob->getBufferPointer() ), p_blob->getBufferSize() );
		}

		E_STAGE _toStage( const SlangStage p_stage )
		{
			switch ( p_stage )
			{
			case SLANG_STAGE_VERTEX: return E_STAGE::VERTEX;
			case SLANG_STAGE_FRAGMENT: return E_STAGE::FRAGMENT;
			case SLANG_STAGE_COMPUTE: return E_STAGE::COMPUTE;
			default: throw GraphicException( "Unsupported Slang stage" );
			}
		}

		SlangCompileTarget _toFormat( const E_TARGET p_target )
		{
			switch ( p_target )
			{
			case E_TARGET::GLSL: return SLANG_GLSL;
			default: throw GraphicException( "Unsupported Slang target" );
			}
		}

		const char * _toProfile( const E_TARGET p_target )
		{
			switch ( p_target )
			{
			case E_TARGET::GLSL: return "glsl_460";
			default: throw GraphicException( "Unsupported Slang target" );
			}
		}
	} // namespace

	SlangCompiler::SlangCompiler( const FilePath & p_searchPath ) : _impl( std::make_unique<Impl>() )
	{
		_impl->searchPath = p_searchPath.string();

		if ( SLANG_FAILED( slang::createGlobalSession( _impl->globalSession.writeRef() ) ) )
		{
			throw GraphicException( "Failed to create Slang global session" );
		}
	}

	SlangCompiler::~SlangCompiler() = default;

	std::vector<CompiledEntryPoint> SlangCompiler::compile( const FilePath & p_path, const E_TARGET p_target ) const
	{
		slang::TargetDesc target {};
		target.format  = _toFormat( p_target );
		target.profile = _impl->globalSession->findProfile( _toProfile( p_target ) );

		const std::array<const char *, 1> searchPaths { _impl->searchPath.c_str() };

		slang::SessionDesc sessionDesc {};
		sessionDesc.targets			= &target;
		sessionDesc.targetCount		= 1;
		sessionDesc.searchPaths		= searchPaths.data();
		sessionDesc.searchPathCount = static_cast<SlangInt>( searchPaths.size() );

		// Create a Slang session.
		Slang::ComPtr<slang::ISession> session;
		if ( SLANG_FAILED( _impl->globalSession->createSession( sessionDesc, session.writeRef() ) ) )
		{
			throw GraphicException( "Failed to create Slang session" );
		}

		// Load the Slang module from the source string.
		const std::string			source = Util::Filesystem::readPath( p_path );
		Slang::ComPtr<slang::IBlob> diagnostics;
		slang::IModule * const		slangModule = session->loadModuleFromSourceString(
			p_path.stem().string().c_str(), p_path.string().c_str(), source.c_str(), diagnostics.writeRef()
		);
		if ( slangModule == nullptr )
		{
			throw GraphicException( "Slang failed to load {}:\n{}", p_path.string(), _toString( diagnostics ) );
		}

		// Compile the module to the target language.
		std::vector<CompiledEntryPoint> entryPoints;
		const SlangInt32				count = slangModule->getDefinedEntryPointCount();
		for ( SlangInt32 i = 0; i < count; ++i )
		{
			Slang::ComPtr<slang::IEntryPoint> entryPoint;
			if ( SLANG_FAILED( slangModule->getDefinedEntryPoint( i, entryPoint.writeRef() ) ) )
			{
				throw GraphicException( "Slang failed to get entry point {} of {}", i, p_path.string() );
			}

			// Compose the module and entry point into a composite component type.
			const std::array<slang::IComponentType *, 2> components { slangModule, entryPoint.get() };
			Slang::ComPtr<slang::IComponentType>		 composed;
			if ( SLANG_FAILED( session->createCompositeComponentType(
					 components.data(),
					 static_cast<SlangInt>( components.size() ),
					 composed.writeRef(),
					 diagnostics.writeRef()
				 ) ) )
			{
				throw GraphicException( "Slang failed to compose {}:\n{}", p_path.string(), _toString( diagnostics ) );
			}

			// Link the composite component type.
			Slang::ComPtr<slang::IComponentType> linked;
			if ( SLANG_FAILED( composed->link( linked.writeRef(), diagnostics.writeRef() ) ) )
			{
				throw GraphicException( "Slang failed to link {}:\n{}", p_path.string(), _toString( diagnostics ) );
			}

			// Get the compiled code for the entry point.
			Slang::ComPtr<slang::IBlob> code;
			if ( SLANG_FAILED( linked->getEntryPointCode( 0, 0, code.writeRef(), diagnostics.writeRef() ) ) )
			{
				throw GraphicException( "Slang failed to generate {}:\n{}", p_path.string(), _toString( diagnostics ) );
			}

			// Get the reflection information for the entry point.
			slang::EntryPointReflection * const reflection = linked->getLayout()->getEntryPointByIndex( 0 );
			entryPoints.emplace_back(
				CompiledEntryPoint { reflection->getName(), _toStage( reflection->getStage() ), _toString( code ) }
			);
		}

		return entryPoints;
	}
} // namespace VTX::Renderer::Shader
