#include <algorithm>
#include <app/action/color_layout.hpp>
#include <app/action/graphics_config.hpp>
#include <app/action/io.hpp>
#include <app/action/material.hpp>
#include <app/action/preset.hpp>
#include <app/action/representation.hpp>
#include <app/fixture.hpp>
#include <app/generic/file.hpp>
#include <app/generic/name.hpp>
#include <app/generic/readonly.hpp>
#include <app/helper/preset.hpp>
#include <app/preset/color_layout.hpp>
#include <app/preset/graphics_config.hpp>
#include <app/preset/material.hpp>
#include <app/preset/representation.hpp>
#include <app/scene/color_layout.hpp>
#include <app/scene/material.hpp>
#include <app/serialization/preset.hpp>
#include <app/serialization/renderer.hpp>
#include <app/services.hpp>
#include <app/session.hpp>
#include <catch2/catch_test_macros.hpp>
#include <core/chemdb/secondary_structure.hpp>
#include <filesystem>
#include <io/json.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <util/action_manager.hpp>
#include <util/constants.hpp>
#include <util/exceptions.hpp>
#include <util/filesystem.hpp>
#include <vector>

namespace
{
	using namespace VTX;
	using namespace VTX::App;

	template<typename T>
	void checkBuiltinPresets( const std::vector<std::string_view> & p_names )
	{
		for ( const std::string_view name : p_names )
		{
			const std::optional<Entity> entity = Helper::Preset::getByName<T>( name );
			REQUIRE( entity.has_value() );
			CHECK( REG().all_of<Generic::ReadOnly, Generic::File>( *entity ) );
			CHECK( std::filesystem::exists( REG().get<Generic::File>( *entity ).path ) );
		}
	}

	template<typename T>
	void checkRoundTrip()
	{
		auto view = REG().view<Generic::Name, T>();
		REQUIRE( view.begin() != view.end() );
		for ( const Entity entity : view )
		{
			const IO::Json::Document json = view.template get<T>( entity );
			const T					 data = json.get<T>();
			CHECK( IO::Json::Document( data ) == json );
		}
	}

	template<typename T>
	std::vector<Entity> getAllByName( const std::string_view p_name )
	{
		std::vector<Entity> entities;
		auto				view = REG().view<Generic::Name, T>();
		for ( const Entity entity : view )
		{
			if ( view.template get<Generic::Name>( entity ).name == p_name )
			{
				entities.push_back( entity );
			}
		}
		return entities;
	}

	void writePreset(
		const FilePath &	   p_path,
		const uint			   p_version,
		const std::string_view p_name,
		const std::string_view p_type = Helper::Preset::TYPE_NAME<App::Preset::Representation>
	)
	{
		IO::Json::Document document;
		document[ "version" ] = p_version;
		document[ "type" ]	  = p_type;
		document[ "name" ]	  = p_name;
		document[ "data" ]	  = App::Preset::Representation {};
		IO::Json::write( p_path, document );
	}
} // namespace

TEST_CASE( "VTX_APP - Preset - Builtin presets", "[preset]" )
{
	App::Fixture app;

	checkBuiltinPresets<App::Preset::Representation>(
		{ "Sticks", "Sticks and Ribbons", "Balls and sticks", "Van der Waals", "Ribbons", "SES" }
	);
	checkBuiltinPresets<App::Preset::ColorLayout>( { "JMol", "CPK", "Rasmol" } );
	checkBuiltinPresets<App::Preset::GraphicsConfig>( { "Default", "Presentation", "Illustration", "PBR Metallic" } );
	checkBuiltinPresets<App::Preset::Material>( { "Default", "Matte", "Plastic", "Polished metal", "Brushed metal" } );

	CHECK(
		REG().get<Generic::Name>( *Helper::Preset::getDefault<App::Preset::Representation>() ).name
		== "Sticks and Ribbons"
	);
	CHECK( REG().get<Generic::Name>( *Helper::Preset::getDefault<App::Preset::ColorLayout>() ).name == "JMol" );
	CHECK( REG().get<Generic::Name>( *Helper::Preset::getDefault<App::Preset::GraphicsConfig>() ).name == "Default" );

	const Entity brushedMetal = *Helper::Preset::getByName<App::Preset::Material>( "Brushed metal" );
	CHECK( REG().get<App::Preset::Material>( brushedMetal ).metallic == 1.f );

	const Entity					 jmol	= *Helper::Preset::getByName<App::Preset::ColorLayout>( "JMol" );
	const App::Preset::ColorLayout & layout = REG().get<App::Preset::ColorLayout>( jmol );
	CHECK( layout.getAtomColor( 6 ) == Util::Color::Rgba( 144, 144, 144 ) );
	CHECK( layout.getChainColor( 1 ) == Util::Color::Rgba( 192, 208, 255 ) );
}

TEST_CASE( "VTX_APP - Preset - Round trip", "[preset]" )
{
	App::Fixture app;

	checkRoundTrip<App::Preset::Representation>();
	checkRoundTrip<App::Preset::ColorLayout>();
	checkRoundTrip<App::Preset::GraphicsConfig>();
	checkRoundTrip<App::Preset::Material>();
}

TEST_CASE( "VTX_APP - Preset - Load directory", "[preset]" )
{
	App::Fixture app;

	const FilePath directory = std::filesystem::temp_directory_path() / "vtx_app_test_presets";
	std::filesystem::remove_all( directory );
	std::filesystem::create_directories( directory );

	writePreset( directory / "valid.vtxpreset", 1, "Test preset" );
	writePreset(
		directory / "newer.vtxpreset", Helper::Preset::VERSION<App::Preset::Representation> + 1, "Newer preset"
	);
	writePreset( directory / "duplicate.vtxpreset", 1, "Sticks" );
	writePreset( directory / "default.vtxpreset", 1, Helper::Preset::DEFAULT_NAME<App::Preset::Representation> );
	writePreset(
		directory / "wrong_type.vtxpreset", 1, "Wrong type preset", Helper::Preset::TYPE_NAME<App::Preset::Material>
	);
	Util::Filesystem::writeFile( directory / "invalid.vtxpreset", "{ \"version\": " );
	writePreset( directory / "ignored.txt", 1, "Ignored preset" );

	ACTION().execute<Action::Preset::LoadDirectory<App::Preset::Representation>>( directory, false );

	const std::optional<Entity> valid = Helper::Preset::getByName<App::Preset::Representation>( "Test preset" );
	REQUIRE( valid.has_value() );
	CHECK( not REG().all_of<Generic::ReadOnly>( *valid ) );
	CHECK( REG().get<Generic::File>( *valid ).path == directory / "valid.vtxpreset" );

	CHECK( not Helper::Preset::exists<App::Preset::Representation>( "Newer preset" ) );
	CHECK( not Helper::Preset::exists<App::Preset::Representation>( "Ignored preset" ) );
	CHECK( not Helper::Preset::exists<App::Preset::Representation>( "Wrong type preset" ) );
	const std::vector<Entity> sticks = getAllByName<App::Preset::Representation>( "Sticks" );
	REQUIRE( sticks.size() == 2 );
	CHECK( REG().all_of<Generic::ReadOnly>( sticks[ 0 ] ) != REG().all_of<Generic::ReadOnly>( sticks[ 1 ] ) );
	CHECK( not REG().all_of<Generic::ReadOnly>( *Helper::Preset::getByName<App::Preset::Representation>( "Sticks" ) ) );
	CHECK(
		REG().get<Generic::File>( *Helper::Preset::getDefault<App::Preset::Representation>() ).path
		== directory / "default.vtxpreset"
	);

	ACTION().execute<Action::Preset::LoadDirectory<App::Preset::Representation>>( directory / "missing", false );

	std::filesystem::remove_all( directory );
}

TEST_CASE( "VTX_APP - Preset - Out of range values", "[preset]" )
{
	App::Fixture app;

	const FilePath directory = std::filesystem::temp_directory_path() / "vtx_app_test_presets_invalid";
	std::filesystem::remove_all( directory );
	std::filesystem::create_directories( directory );

	App::Preset::GraphicsConfig config;
	config.ssao		   = Renderer::Config::SSAO {};
	config.ssao->scale = 0.f;

	IO::Json::Document ssao;
	ssao[ "version" ] = Helper::Preset::VERSION<App::Preset::GraphicsConfig>;
	ssao[ "type" ]	  = Helper::Preset::TYPE_NAME<App::Preset::GraphicsConfig>;
	ssao[ "name" ]	  = "Clamped SSAO";
	ssao[ "data" ]	  = config;
	IO::Json::write( directory / "ssao.vtxpreset", ssao );

	IO::Json::Document shading				 = ssao;
	shading[ "name" ]						 = "Invalid shading";
	shading[ "data" ][ "ssao" ][ "scale" ]	 = Renderer::Config::SSAO_SCALE_DEFAULT;
	shading[ "data" ][ "shading" ][ "mode" ] = "COUNT";
	IO::Json::write( directory / "shading.vtxpreset", shading );

	ACTION().execute<Action::Preset::LoadDirectory<App::Preset::GraphicsConfig>>( directory, false );

	const std::optional<Entity> clamped = Helper::Preset::getByName<App::Preset::GraphicsConfig>( "Clamped SSAO" );
	REQUIRE( clamped.has_value() );
	REQUIRE( REG().get<App::Preset::GraphicsConfig>( *clamped ).ssao.has_value() );
	CHECK( REG().get<App::Preset::GraphicsConfig>( *clamped ).ssao->scale == Renderer::Config::SSAO_SCALE_MIN );
	CHECK( not Helper::Preset::exists<App::Preset::GraphicsConfig>( "Invalid shading" ) );

	ACTION().execute<Action::Preset::Add<App::Preset::Representation>>( std::string_view( "Clamped representation" ) );
	const Entity representation = *Helper::Preset::getByName<App::Preset::Representation>( "Clamped representation" );
	ACTION().execute<Action::Representation::Change<Renderer::E_REPRESENTATION_VALUES::RADIUS_CYLINDER, float>>(
		representation, 100.f
	);
	CHECK( REG().get<App::Preset::Representation>( representation ).radiusCylinder == Renderer::RADIUS_CYLINDER_MAX );

	std::filesystem::remove_all( directory );
}

TEST_CASE( "VTX_APP - Preset - Import", "[preset]" )
{
	App::Fixture app;

	const FilePath directory = std::filesystem::temp_directory_path() / "vtx_app_test_presets_import";
	std::filesystem::remove_all( directory );
	std::filesystem::create_directories( directory );

	writePreset( directory / "imported.vtxpreset", 1, "Sticks" );
	writePreset( directory / "opened.vtxpreset", 1, "Opened preset" );
	writePreset( directory / "unknown.vtxpreset", 1, "Unknown type preset", "unknown" );
	writePreset(
		directory / "newer.vtxpreset", Helper::Preset::VERSION<App::Preset::Representation> + 1, "Newer preset"
	);

	IO::Json::Document layout;
	layout[ "version" ] = Helper::Preset::VERSION<App::Preset::ColorLayout>;
	layout[ "type" ]	= Helper::Preset::TYPE_NAME<App::Preset::ColorLayout>;
	layout[ "name" ]	= "Imported layout";
	layout[ "data" ]	= App::Preset::ColorLayout {};
	IO::Json::write( directory / "layout.vtxpreset", layout );

	ACTION().execute<Action::Preset::Import>( directory / "imported.vtxpreset" );
	ACTION().execute<Action::Preset::Import>( directory / "layout.vtxpreset" );
	ACTION().execute<Action::IO::Open>( directory / "opened.vtxpreset" );
	ACTION().execute<Action::Preset::Import>( directory / "unknown.vtxpreset" );
	ACTION().execute<Action::Preset::Import>( directory / "newer.vtxpreset" );

	CHECK( getAllByName<App::Preset::Representation>( "Sticks" ).size() == 1 );
	const std::optional<Entity> imported = Helper::Preset::getByName<App::Preset::Representation>( "Sticks_2" );
	REQUIRE( imported.has_value() );
	CHECK( not REG().all_of<Generic::ReadOnly>( *imported ) );

	CHECK( not REG().all_of<Generic::File>( *imported ) );
	CHECK( not std::filesystem::exists( SESSION().getRepresentationsDir() / "imported.vtxpreset" ) );

	const std::optional<Entity> opened = Helper::Preset::getByName<App::Preset::Representation>( "Opened preset" );
	REQUIRE( opened.has_value() );
	CHECK( not REG().all_of<Generic::File>( *opened ) );

	const std::optional<Entity> importedLayout
		= Helper::Preset::getByName<App::Preset::ColorLayout>( "Imported layout" );
	REQUIRE( importedLayout.has_value() );
	CHECK( ECS::getFirstComponent<App::Scene::ColorLayout>().preset == *importedLayout );
	CHECK( not std::filesystem::exists( SESSION().getColorLayoutsDir() / "layout.vtxpreset" ) );

	CHECK( not Helper::Preset::exists<App::Preset::Representation>( "Unknown type preset" ) );
	CHECK( not Helper::Preset::exists<App::Preset::Representation>( "Newer preset" ) );

	std::filesystem::remove_all( directory );
}

TEST_CASE( "VTX_APP - Preset - Color layout entries", "[preset]" )
{
	const IO::Json::Document json = IO::Json::Document::parse( R"({
		"atoms": { "C": "#112233FF", "cl": "#445566FF", "XX": "#000000FF" },
		"chains": { "B": "#778899FF", "HETATM_B": "#AABBCCFF" },
		"ribbons": { "STRAND": "#FFC800FF" },
		"custom": [ "#010203FF" ]
	})" );

	const App::Preset::ColorLayout layout = json.get<App::Preset::ColorLayout>();

	CHECK( layout.getAtomColor( 6 ) == Util::Color::Rgba( 0x11, 0x22, 0x33 ) );
	CHECK( layout.getAtomColor( 17 ) == Util::Color::Rgba( 0x44, 0x55, 0x66 ) );
	CHECK( layout.getAtomColor( 7 ) == COLOR_WHITE );
	CHECK( layout.getChainColor( 2 ) == Util::Color::Rgba( 0x77, 0x88, 0x99 ) );
	CHECK(
		layout.colors[ static_cast<size_t>( App::Preset::E_LAYOUT_COLOR_INDEX::CHAIN_HETATM_1 ) ]
		== Util::Color::Rgba( 0xAA, 0xBB, 0xCC )
	);
	CHECK(
		layout.colors
			[ App::Preset::LAYOUT_OFFSET_RIBBONS + static_cast<int>( Core::ChemDB::SecondaryStructure::TYPE::STRAND ) ]
		== Util::Color::Rgba( 255, 200, 0 )
	);
	CHECK( layout.getCustomColor( 0 ) == Util::Color::Rgba( 1, 2, 3 ) );
	CHECK( layout.getCustomColor( 1 ) == COLOR_WHITE );
}

TEST_CASE( "VTX_APP - Preset - Read-only", "[preset]" )
{
	App::Fixture app;

	const Entity sticks = *Helper::Preset::getByName<App::Preset::Representation>( "Sticks" );

	Action::Preset::Rename<App::Preset::Representation> rename;
	CHECK_THROWS_AS( Util::ActionManager::run( rename, sticks, std::string_view( "Renamed" ) ), VTXException );
	CHECK( REG().get<Generic::Name>( sticks ).name == "Sticks" );

	Action::Preset::Delete<App::Preset::Representation> remove;
	CHECK_THROWS_AS( Util::ActionManager::run( remove, sticks ), VTXException );
	CHECK( REG().valid( sticks ) );

	const float radius = REG().get<App::Preset::Representation>( sticks ).radiusCylinder;
	Action::Representation::Change<Renderer::E_REPRESENTATION_VALUES::RADIUS_CYLINDER, float> changeRepresentation;
	CHECK_THROWS_AS( Util::ActionManager::run( changeRepresentation, sticks, radius + 1.f ), VTXException );
	CHECK( REG().get<App::Preset::Representation>( sticks ).radiusCylinder == radius );

	const Entity				   jmol = *Helper::Preset::getByName<App::Preset::ColorLayout>( "JMol" );
	Action::ColorLayout::Randomize randomize;
	CHECK_THROWS_AS( Util::ActionManager::run( randomize, jmol ), VTXException );

	const Entity defaultConfig = *Helper::Preset::getByName<App::Preset::GraphicsConfig>( "Default" );
	Action::GraphicsConfig::Change<Renderer::E_GRAPHICS_CONFIG_VALUES::LIGHT_INTENSITY, float> changeConfig;
	CHECK_THROWS_AS( Util::ActionManager::run( changeConfig, defaultConfig, 0.5f ), VTXException );

	const Entity matte = *Helper::Preset::getByName<App::Preset::Material>( "Matte" );
	Action::Material::Change<Renderer::E_MATERIAL_VALUES::ROUGHNESS, float> changeMaterial;
	CHECK_THROWS_AS( Util::ActionManager::run( changeMaterial, matte, 0.25f ), VTXException );

	ACTION().execute<Action::Preset::Duplicate<App::Preset::Representation>>(
		sticks, std::optional<std::string_view>( "Sticks copy" )
	);
	const std::optional<Entity> copy = Helper::Preset::getByName<App::Preset::Representation>( "Sticks copy" );
	REQUIRE( copy.has_value() );
	CHECK( not REG().any_of<Generic::ReadOnly, Generic::File>( *copy ) );

	ACTION().execute<Action::Preset::Rename<App::Preset::Representation>>( *copy, std::string_view( "My sticks" ) );
	CHECK( REG().get<Generic::Name>( *copy ).name == "My sticks" );

	ACTION().execute<Action::Representation::Change<Renderer::E_REPRESENTATION_VALUES::RADIUS_CYLINDER, float>>(
		*copy, radius + 1.f
	);
	CHECK( REG().get<App::Preset::Representation>( *copy ).radiusCylinder == radius + 1.f );

	ACTION().execute<Action::Preset::Delete<App::Preset::Representation>>( *copy );
	CHECK( not REG().valid( *copy ) );
}

TEST_CASE( "VTX_APP - Preset - Unique names", "[preset]" )
{
	App::Fixture app;

	using Representation = App::Preset::Representation;

	const Entity sticks = *Helper::Preset::getByName<Representation>( "Sticks" );

	ACTION().execute<Action::Preset::Duplicate<Representation>>( sticks, std::nullopt );
	ACTION().execute<Action::Preset::Duplicate<Representation>>( sticks, std::nullopt );
	REQUIRE( Helper::Preset::exists<Representation>( "Sticks (copy)" ) );
	REQUIRE( Helper::Preset::exists<Representation>( "Sticks (copy)_2" ) );

	ACTION().execute<Action::Preset::Duplicate<Representation>>( sticks, std::optional<std::string_view>( "sticks" ) );
	const std::optional<Entity> copy = Helper::Preset::getByName<Representation>( "sticks_2" );
	REQUIRE( copy.has_value() );

	ACTION().execute<Action::Preset::Rename<Representation>>( *copy, std::string_view( "Sticks (copy)" ) );
	CHECK( REG().get<Generic::Name>( *copy ).name == "Sticks (copy)_3" );

	ACTION().execute<Action::Preset::Rename<Representation>>( *copy, std::string_view( "sticks (COPY)_3" ) );
	CHECK( REG().get<Generic::Name>( *copy ).name == "sticks (COPY)_3" );

	ACTION().execute<Action::Preset::Add<Representation>>( std::nullopt, std::nullopt );
	ACTION().execute<Action::Preset::Add<Representation>>( std::nullopt, std::nullopt );
	CHECK( Helper::Preset::exists<Representation>( Action::Preset::DEFAULT_PRESET_NAME ) );
	CHECK( Helper::Preset::exists<Representation>( "New preset_2" ) );
}

TEST_CASE( "VTX_APP - Preset - Default values", "[preset]" )
{
	const App::Preset::ColorLayout layout {};
	for ( const Util::Color::Rgba & color : layout.colors )
	{
		REQUIRE( color == COLOR_WHITE );
	}

	const App::Preset::GraphicsConfig config {};
	CHECK( config.ssao.has_value() == Renderer::Config::ACTIVE_SSAO_DEFAULT );
	CHECK( config.outline.has_value() == Renderer::Config::ACTIVE_OUTLINE_DEFAULT );
	CHECK( config.fog.has_value() == Renderer::Config::ACTIVE_FOG_DEFAULT );
	CHECK( config.chromaticAberration.has_value() == Renderer::Config::ACTIVE_CHROMAB_DEFAULT );
	CHECK( config.pixelize.has_value() == Renderer::Config::ACTIVE_PIXELIZE_DEFAULT );
	CHECK( config.crt.has_value() == Renderer::Config::ACTIVE_CRT_DEFAULT );
	CHECK( config.selection.has_value() == Renderer::Config::ACTIVE_SELECTION_DEFAULT );
	CHECK( config.shading.colorLight == Renderer::Config::COLOR_LIGHT_DEFAULT );
	CHECK( config.selection->color == Renderer::Config::COLOR_SELECTION_DEFAULT );

	const App::Preset::Representation representation {};
	CHECK( representation.radiusCylinder == Renderer::RADIUS_CYLINDER_DEFAULT );
	CHECK( representation.sesComputeMode == Renderer::SES_COMPUTE_MODE_DEFAULT );

	const IO::Json::Document empty = IO::Json::Document::object();
	CHECK( IO::Json::Document( empty.get<App::Preset::GraphicsConfig>() ) == IO::Json::Document( config ) );
	CHECK( IO::Json::Document( empty.get<App::Preset::Representation>() ) == IO::Json::Document( representation ) );
	CHECK( IO::Json::Document( empty.get<App::Preset::ColorLayout>() ) == IO::Json::Document( layout ) );
}

TEST_CASE( "VTX_APP - Preset - Scene material", "[preset]" )
{
	App::Fixture app;

	const Entity defaultMaterial = *Helper::Preset::getDefault<App::Preset::Material>();
	CHECK( ECS::getFirstComponent<App::Scene::Material>().preset == defaultMaterial );

	ACTION().execute<Action::Preset::Duplicate<App::Preset::Material>>(
		*Helper::Preset::getByName<App::Preset::Material>( "Brushed metal" ),
		std::optional<std::string_view>( "My metal" )
	);
	const Entity myMetal = *Helper::Preset::getByName<App::Preset::Material>( "My metal" );
	ACTION().execute<Action::Preset::Apply<App::Preset::Material>>( myMetal );
	CHECK( ECS::getFirstComponent<App::Scene::Material>().preset == myMetal );

	ACTION().execute<Action::Material::Change<Renderer::E_MATERIAL_VALUES::ROUGHNESS, float>>( myMetal, 0.25f );
	CHECK( REG().get<App::Preset::Material>( myMetal ).roughness == 0.25f );

	ACTION().execute<Action::Preset::Duplicate<App::Preset::Material>>(
		*Helper::Preset::getByName<App::Preset::Material>( "Matte" ), std::optional<std::string_view>( "My matte" )
	);
	const Entity matte = *Helper::Preset::getByName<App::Preset::Material>( "My matte" );
	ACTION().execute<Action::Material::Change<Renderer::E_MATERIAL_VALUES::ALBEDO_TEXTURE, FilePath>>(
		matte, FilePath( "albedo.png" )
	);
	REQUIRE( REG().get<App::Preset::Material>( matte ).albedoTexture.has_value() );
	CHECK( REG().get<App::Preset::Material>( matte ).albedoTexture->path == "albedo.png" );

	ACTION().execute<Action::Material::Change<Renderer::E_MATERIAL_VALUES::ALBEDO_TEXTURE, FilePath>>(
		matte, FilePath {}
	);
	CHECK( not REG().get<App::Preset::Material>( matte ).albedoTexture.has_value() );
}
