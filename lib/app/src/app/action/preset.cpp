#include "app/action/preset.hpp"
#include "app/preset/color_layout.hpp"
#include "app/session.hpp"

namespace VTX::App::Action::Preset
{
	void LoadAll::execute()
	{
		const Session & session = SESSION();
		ACTION().execute<Load<App::Preset::ColorLayout>>(
			session.getDefaultColorLayoutsDir(), session.getColorLayoutsDir()
		);
		ACTION().execute<Load<App::Preset::Representation>>(
			session.getDefaultRepresentationsDir(), session.getRepresentationsDir()
		);
		ACTION().execute<Load<App::Preset::Material>>( session.getDefaultMaterialsDir(), session.getMaterialsDir() );
		ACTION().execute<Load<App::Preset::GraphicsConfig>>(
			session.getDefaultGraphicsConfigsDir(), session.getGraphicsConfigsDir()
		);
	}

	void Import::execute( const FilePath & p_path )
	{
		try
		{
			VTX::IO::Json::Document document = VTX::IO::Json::read( p_path );
			const std::string		type	 = document.at( "type" ).get<std::string>();
			const Session &			session	 = SESSION();

			if ( type == Helper::Preset::TYPE_NAME<App::Preset::Representation> )
			{
				_import<App::Preset::Representation>( document, p_path, session.getRepresentationsDir() );
			}
			else if ( type == Helper::Preset::TYPE_NAME<App::Preset::ColorLayout> )
			{
				_import<App::Preset::ColorLayout>( document, p_path, session.getColorLayoutsDir() );
			}
			else if ( type == Helper::Preset::TYPE_NAME<App::Preset::GraphicsConfig> )
			{
				_import<App::Preset::GraphicsConfig>( document, p_path, session.getGraphicsConfigsDir() );
			}
			else if ( type == Helper::Preset::TYPE_NAME<App::Preset::Material> )
			{
				_import<App::Preset::Material>( document, p_path, session.getMaterialsDir() );
			}
			else
			{
				throw VTXException( "unknown preset type \"{}\"", type );
			}
		}
		catch ( const std::exception & p_e )
		{
			throw VTXException( "Can not import preset {}: {}", p_path.string(), p_e.what() );
		}
	}

	template<typename T>
	void Import::_import(
		VTX::IO::Json::Document & p_document,
		const FilePath &		  p_path,
		[[maybe_unused]] const FilePath & p_userDirectory
	)
	{
		T data = Detail::read<T>( p_document );

		const std::string name
			= Helper::Preset::generateUniqueName<T>( p_document.at( "name" ).get<std::string>() );

		// std::filesystem::create_directories( p_userDirectory );
		// FilePath destination = p_userDirectory / p_path.filename();
		// Util::Filesystem::generateUniqueFileName( destination );
		// VTX::IO::Json::write( destination, p_document );
		// VTX_INFO( "Preset \"{}\" imported to {}", name, destination.string() );

		// const Entity entity = Detail::create<T>( name, std::move( data ), destination, false );
		const Entity entity = Detail::create<T>( name, std::move( data ), std::nullopt, false );
		VTX_INFO( "Preset \"{}\" imported from {}", name, p_path.string() );
		ACTION().execute<Apply<T>>( entity );
	}
} // namespace VTX::App::Action::Preset
