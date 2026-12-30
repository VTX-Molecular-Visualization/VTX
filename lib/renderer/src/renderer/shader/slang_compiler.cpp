#include "renderer/shader/slang_compiler.hpp"
#include <algorithm>
#include <array>
#include <regex>
#include <slang-com-ptr.h>
#include <slang.h>
#include <span>
#include <string_view>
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

	namespace
	{
		// Slang blob to string.
		std::string _toString( slang::IBlob * const p_blob )
		{
			if ( p_blob == nullptr )
			{
				return {};
			}

			return std::string( static_cast<const char *>( p_blob->getBufferPointer() ), p_blob->getBufferSize() );
		}

		// Rename storage blocks in the given code.
		std::string _renameStorageBlocks( const std::string & p_code )
		{
			static const std::regex STORAGE_BLOCK( R"(buffer\s+\w+(\s*\{[^}]*\}\s*)(\w+);)" );
			return std::regex_replace( p_code, STORAGE_BLOCK, "buffer block_$2$1$2;" );
		}

		// Convert Slang stage to internal stage.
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

		// Convert internal target to Slang format.
		SlangCompileTarget _toFormat( const E_TARGET p_target )
		{
			switch ( p_target )
			{
			case E_TARGET::GLSL: return SLANG_GLSL;
			default: throw GraphicException( "Unsupported Slang target" );
			}
		}

		// Convert internal target to Slang profile.
		const char * _toProfile( const E_TARGET p_target )
		{
			switch ( p_target )
			{
			case E_TARGET::GLSL: return "glsl_460";
			default: throw GraphicException( "Unsupported Slang target" );
			}
		}

		// Convert Slang type layout to internal parameter kind.
		E_PARAMETER_KIND _toParameterKind(
			slang::TypeLayoutReflection * const p_typeLayout,
			const char * const					p_name,
			const FilePath &					p_path
		)
		{
			switch ( p_typeLayout->getKind() )
			{
			case slang::TypeReflection::Kind::ConstantBuffer: return E_PARAMETER_KIND::UNIFORM_BUFFER;
			case slang::TypeReflection::Kind::Resource:
			{
				const SlangResourceShape		 shape	   = p_typeLayout->getResourceShape();
				const SlangResourceShapeIntegral baseShape = shape & SLANG_RESOURCE_BASE_SHAPE_MASK;
				if ( baseShape == SLANG_STRUCTURED_BUFFER || baseShape == SLANG_BYTE_ADDRESS_BUFFER )
				{
					return E_PARAMETER_KIND::STORAGE_BUFFER;
				}
				if ( ( shape & SLANG_TEXTURE_COMBINED_FLAG ) != 0
					 && p_typeLayout->getResourceAccess() == SLANG_RESOURCE_ACCESS_READ )
				{
					return E_PARAMETER_KIND::TEXTURE;
				}
				break;
			}
			case slang::TypeReflection::Kind::ParameterBlock:
				throw GraphicException(
					"Slang parameter '{}' of {} is a ParameterBlock, not supported by the GLSL target",
					p_name,
					p_path.string()
				);
			default: break;
			}

			throw GraphicException( "Unsupported Slang parameter '{}' of {}", p_name, p_path.string() );
		}

		// Reflect fields of a Slang type layout.
		std::vector<UniformField> _reflectFields( slang::TypeLayoutReflection * const p_typeLayout )
		{
			std::vector<UniformField> fields;
			const uint32_t			  count = p_typeLayout->getFieldCount();
			fields.reserve( count );
			for ( uint32_t i = 0; i < count; ++i )
			{
				slang::VariableLayoutReflection * const field = p_typeLayout->getFieldByIndex( i );
				fields.emplace_back( UniformField { field->getName(), static_cast<uint32_t>( field->getOffset() ) } );
			}

			return fields;
		}

		// Check if a Slang parameter is used based on metadata.
		bool _isUsed(
			slang::VariableLayoutReflection * const			 p_parameter,
			std::span<const Slang::ComPtr<slang::IMetadata>> p_metadata
		)
		{
			if ( p_metadata.empty() )
			{
				return true;
			}

			const SlangParameterCategory category = static_cast<SlangParameterCategory>( p_parameter->getCategory() );
			for ( const Slang::ComPtr<slang::IMetadata> & metadata : p_metadata )
			{
				bool			  used	 = false;
				const SlangResult result = metadata->isParameterLocationUsed(
					category, p_parameter->getBindingSpace(), p_parameter->getBindingIndex(), used
				);

				// Keep parameter if failed.
				if ( SLANG_FAILED( result ) || used )
				{
					return true;
				}
			}

			return false;
		}

		// Reflect parameters of a Slang program layout.
		std::vector<Parameter> _reflectParameters(
			slang::ProgramLayout * const					 p_layout,
			const FilePath &								 p_path,
			std::span<const Slang::ComPtr<slang::IMetadata>> p_metadata
		)
		{
			std::vector<Parameter> parameters;
			const uint32_t		   count = p_layout->getParameterCount();
			parameters.reserve( count );
			for ( uint32_t i = 0; i < count; ++i )
			{
				slang::VariableLayoutReflection * const parameter = p_layout->getParameterByIndex( i );
				if ( not _isUsed( parameter, p_metadata ) )
				{
					continue;
				}

				slang::TypeLayoutReflection * const typeLayout = parameter->getTypeLayout();
				const E_PARAMETER_KIND				kind = _toParameterKind( typeLayout, parameter->getName(), p_path );

				if ( parameter->getBindingSpace() != 0 )
				{
					throw GraphicException(
						"Slang parameter '{}' of {} uses a descriptor set, not supported by the GLSL target",
						parameter->getName(),
						p_path.string()
					);
				}

				std::vector<UniformField> fields;
				if ( kind == E_PARAMETER_KIND::UNIFORM_BUFFER )
				{
					fields = _reflectFields( typeLayout->getElementTypeLayout() );
				}

				parameters.emplace_back(
					Parameter { parameter->getName(),
								kind,
								static_cast<uint32_t>( parameter->getBindingIndex() ),
								std::move( fields ) }
				);
			}

			return parameters;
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

	CompiledProgram SlangCompiler::compile(
		const FilePath &			 p_path,
		const E_TARGET				 p_target,
		std::span<const std::string> p_entryPoints
	) const
	{
		const FilePath path = FilePath( _impl->searchPath ) / p_path;

		slang::TargetDesc target {};
		target.format  = _toFormat( p_target );
		target.profile = _impl->globalSession->findProfile( _toProfile( p_target ) );

		const std::array<const char *, 1> searchPaths { _impl->searchPath.c_str() };

		slang::SessionDesc sessionDesc {};
		sessionDesc.targets					= &target;
		sessionDesc.targetCount				= 1;
		sessionDesc.searchPaths				= searchPaths.data();
		sessionDesc.searchPathCount			= static_cast<SlangInt>( searchPaths.size() );
		sessionDesc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_ROW_MAJOR;

		// Create a Slang session.
		Slang::ComPtr<slang::ISession> session;
		if ( SLANG_FAILED( _impl->globalSession->createSession( sessionDesc, session.writeRef() ) ) )
		{
			throw GraphicException( "Failed to create Slang session" );
		}

		// Load the Slang module from the source string.
		const std::string			source = Util::Filesystem::readPath( path );
		Slang::ComPtr<slang::IBlob> diagnostics;
		slang::IModule * const		slangModule = session->loadModuleFromSourceString(
			path.stem().string().c_str(), path.string().c_str(), source.c_str(), diagnostics.writeRef()
		);
		if ( slangModule == nullptr )
		{
			throw GraphicException( "Slang failed to load {}:\n{}", path.string(), _toString( diagnostics ) );
		}

		// Compile the module to the target language.
		const SlangInt32 count = p_entryPoints.empty() ? slangModule->getDefinedEntryPointCount()
													   : static_cast<SlangInt32>( p_entryPoints.size() );
		std::vector<Slang::ComPtr<slang::IEntryPoint>> slangEntryPoints( static_cast<size_t>( count ) );
		std::vector<slang::IComponentType *>		   components { slangModule };
		for ( SlangInt32 i = 0; i < count; ++i )
		{
			Slang::ComPtr<slang::IEntryPoint> & entryPoint = slangEntryPoints[ static_cast<size_t>( i ) ];
			if ( p_entryPoints.empty() )
			{
				if ( SLANG_FAILED( slangModule->getDefinedEntryPoint( i, entryPoint.writeRef() ) ) )
				{
					throw GraphicException( "Slang failed to get entry point {} of {}", i, path.string() );
				}
			}
			else
			{
				const std::string & name = p_entryPoints[ static_cast<size_t>( i ) ];
				if ( SLANG_FAILED( slangModule->findEntryPointByName( name.c_str(), entryPoint.writeRef() ) ) )
				{
					throw GraphicException( "Slang failed to find entry point '{}' of {}", name, path.string() );
				}
			}
			components.push_back( entryPoint.get() );
		}

		// Compose the module and entry point into a composite component type.
		Slang::ComPtr<slang::IComponentType> composed;
		if ( SLANG_FAILED( session->createCompositeComponentType(
				 components.data(),
				 static_cast<SlangInt>( components.size() ),
				 composed.writeRef(),
				 diagnostics.writeRef()
			 ) ) )
		{
			throw GraphicException( "Slang failed to compose {}:\n{}", path.string(), _toString( diagnostics ) );
		}

		// Link the composite component type.
		Slang::ComPtr<slang::IComponentType> linked;
		if ( SLANG_FAILED( composed->link( linked.writeRef(), diagnostics.writeRef() ) ) )
		{
			throw GraphicException( "Slang failed to link {}:\n{}", path.string(), _toString( diagnostics ) );
		}

		slang::ProgramLayout * const layout = linked->getLayout();

		CompiledProgram program;
		for ( SlangInt32 i = 0; i < count; ++i )
		{
			// Get the compiled code for the entry point.
			Slang::ComPtr<slang::IBlob> code;
			if ( SLANG_FAILED( linked->getEntryPointCode( i, 0, code.writeRef(), diagnostics.writeRef() ) ) )
			{
				throw GraphicException( "Slang failed to generate {}:\n{}", path.string(), _toString( diagnostics ) );
			}

			// Get the reflection information for the entry point.
			const std::string source
				= p_target == E_TARGET::GLSL ? _renameStorageBlocks( _toString( code ) ) : _toString( code );

			slang::EntryPointReflection * const reflection = layout->getEntryPointByIndex( i );
			program.entryPoints.emplace_back(
				CompiledEntryPoint { reflection->getName(), _toStage( reflection->getStage() ), source }
			);
		}

		// Get the metadata.
		// Shaders can choses to not use all entry points.
		// Used for transparence, same code compiled for multiple entry points.
		std::vector<Slang::ComPtr<slang::IMetadata>> metadata;
		if ( not p_entryPoints.empty() )
		{
			metadata.resize( static_cast<size_t>( count ) );
			for ( SlangInt32 i = 0; i < count; ++i )
			{
				if ( SLANG_FAILED( linked->getEntryPointMetadata(
						 i, 0, metadata[ static_cast<size_t>( i ) ].writeRef(), diagnostics.writeRef()
					 ) ) )
				{
					throw GraphicException(
						"Slang failed to get metadata of {}:\n{}", path.string(), _toString( diagnostics )
					);
				}
			}
		}

		program.parameters = _reflectParameters( layout, path, metadata );

		return program;
	}
} // namespace VTX::Renderer::Shader
