#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <util/color/rgba.hpp>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <util/filesystem.hpp>
#include <util/json.hpp>
#include <util/types.hpp>
#include <vector>

namespace VTX::Test::Json
{
	enum class E_JSON_TEST
	{
		ALPHA,
		BETA,
		COUNT
	};

	enum class E_JSON_TEST_BITMASK : uint8_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		NONE  = 0,
		RED	  = 1u << 0,
		GREEN = 1u << 1,
		BLUE  = 1u << 2,
	};
} // namespace VTX::Test::Json

using VTX::Test::Json::E_JSON_TEST;
using VTX::Test::Json::E_JSON_TEST_BITMASK;

TEST_CASE( "Util::Json::Glm", "[unit]" )
{
	using VTX::Util::Json::Document;

	const VTX::Vec3f vec3 { 1.f, -2.5f, 3.25f };
	const Document	 jsonVec3 = vec3;
	REQUIRE( jsonVec3.is_array() );
	REQUIRE( jsonVec3.size() == 3 );
	CHECK( jsonVec3.get<VTX::Vec3f>() == vec3 );

	const VTX::Vec4i vec4 { 1, 2, 3, 4 };
	CHECK( Document( vec4 ).get<VTX::Vec4i>() == vec4 );

	const VTX::Quatf quat { 0.5f, 0.1f, 0.2f, 0.3f };
	const Document	 jsonQuat = quat;
	REQUIRE( jsonQuat.size() == 4 );
	CHECK( jsonQuat.at( 0 ).get<float>() == quat.x );
	CHECK( jsonQuat.at( 3 ).get<float>() == quat.w );
	CHECK( jsonQuat.get<VTX::Quatf>() == quat );

	VTX::Mat4f mat( 1.f );
	mat[ 3 ] = VTX::Vec4f { 10.f, 20.f, 30.f, 1.f };
	const Document jsonMat = mat;
	REQUIRE( jsonMat.size() == 4 );
	REQUIRE( jsonMat.at( 3 ).size() == 4 );
	CHECK( jsonMat.at( 3 ).at( 0 ).get<float>() == 10.f );
	CHECK( jsonMat.get<VTX::Mat4f>() == mat );
}

TEST_CASE( "Util::Json::Rgba", "[unit]" )
{
	using VTX::Util::Json::Document;

	using VTX::Util::Color::Rgba;

	const Rgba	   opaque { 18, 20, 24 };
	const Document jsonOpaque = opaque;
	REQUIRE( jsonOpaque.is_string() );
	CHECK( jsonOpaque.get<std::string>() == "#121418FF" );
	CHECK( jsonOpaque.get<Rgba>() == opaque );

	const Rgba	   transparent { 255, 64, 0, 128 };
	const Document jsonTransparent = transparent;
	CHECK( jsonTransparent.get<std::string>() == "#FF400080" );
	CHECK( jsonTransparent.get<Rgba>() == transparent );

	CHECK( Document( "#ff4000" ).get<Rgba>() == Rgba( 255, 64, 0 ) );
	CHECK( Rgba( 1.5f, -0.2f, 0.5f ).toHexaString() == "#FF0080FF" );
	CHECK( Rgba::toHexaString( transparent ) == "#FF400080" );
	CHECK( Rgba( std::string_view( "#FF400080" ) ) == transparent );

	Rgba color;
	color.fromHexaString( "#121418" );
	CHECK( color == opaque );

	Rgba staticColor;
	Rgba::fromHexaString( "#FF400080", staticColor );
	CHECK( staticColor == transparent );
	CHECK_THROWS_AS( color.fromHexaString( "#12141" ), std::invalid_argument );

	CHECK_THROWS_AS( Document( "FF4000" ).get<Rgba>(), std::invalid_argument );
	CHECK_THROWS_AS( Document( "#FF40" ).get<Rgba>(), std::invalid_argument );
	CHECK_THROWS_AS( Document( "#FF40GG" ).get<Rgba>(), std::invalid_argument );
	CHECK_THROWS_AS( Document( "#-F4000" ).get<Rgba>(), std::invalid_argument );
	CHECK_THROWS_AS( Document::array( { 0.1f, 0.2f, 0.3f } ).get<Rgba>(), nlohmann::json::type_error );
}

TEST_CASE( "Util::Json::RoundTrip", "[unit]" )
{
	using VTX::Util::Color::Rgba;
	using VTX::Util::Json::Document;

	const auto roundTrip = []<typename T>( const T & p_value ) -> T
	{ return Document::parse( Document( p_value ).dump() ).template get<T>(); };

	for ( int channel = 0; channel < 256; ++channel )
	{
		const Rgba color { channel, 255 - channel, channel, 255 - channel };
		Rgba	   current = color;
		for ( int i = 0; i < 5; ++i )
		{
			current = roundTrip( current );
			REQUIRE( current == color );
		}
	}

	const Rgba arbitrary { 0.62f, 0.37f, 0.123456f, 0.999f };
	const Rgba quantized = roundTrip( arbitrary );
	CHECK( quantized != arbitrary );
	CHECK( roundTrip( quantized ) == quantized );
	CHECK( roundTrip( roundTrip( quantized ) ) == quantized );

	for ( const float value : { 0.f, 0.1f, 0.15f, 1.4f, -2.5f, 3.14159265f, 1e-7f, 123456.789f } )
	{
		float current = value;
		for ( int i = 0; i < 5; ++i )
		{
			current = roundTrip( current );
			REQUIRE( current == value );
		}
	}

	const VTX::Vec3f vec { 0.1f, 0.2f, 0.3f };
	CHECK( roundTrip( roundTrip( vec ) ) == vec );
}

TEST_CASE( "Util::Json::Optional", "[unit]" )
{
	using VTX::Util::Json::Document;

	const std::optional<VTX::Vec3f> value { VTX::Vec3f { 1.f, 2.f, 3.f } };
	const std::optional<VTX::Vec3f> empty {};

	const Document jsonValue = value;
	const Document jsonEmpty = empty;
	CHECK( jsonValue.is_array() );
	CHECK( jsonEmpty.is_null() );
	CHECK( jsonValue.get<std::optional<VTX::Vec3f>>() == value );
	CHECK( jsonEmpty.get<std::optional<VTX::Vec3f>>() == empty );

	Document object;
	object[ "present" ] = value;
	object[ "null" ]	= empty;
	CHECK( object.value( "present", empty ) == value );
	CHECK( object.value( "null", value ) == empty );
	CHECK( object.value( "missing", value ) == value );
}

TEST_CASE( "Util::Json::Enum", "[unit]" )
{
	using VTX::Util::Json::Document;

	const Document json = E_JSON_TEST::BETA;
	REQUIRE( json.is_string() );
	CHECK( json.get<std::string>() == "BETA" );
	CHECK( json.get<E_JSON_TEST>() == E_JSON_TEST::BETA );

	CHECK_THROWS_AS( Document( "GAMMA" ).get<E_JSON_TEST>(), std::invalid_argument );
	CHECK_THROWS_AS( Document( "COUNT" ).get<E_JSON_TEST>(), std::invalid_argument );

	const E_JSON_TEST_BITMASK flags	   = E_JSON_TEST_BITMASK::RED | E_JSON_TEST_BITMASK::BLUE;
	const Document			  jsonBits = flags;
	REQUIRE( jsonBits.is_array() );
	REQUIRE( jsonBits.size() == 2 );
	CHECK( jsonBits.at( 0 ).get<std::string>() == "RED" );
	CHECK( jsonBits.at( 1 ).get<std::string>() == "BLUE" );
	CHECK( jsonBits.get<E_JSON_TEST_BITMASK>() == flags );

	const Document jsonNone = E_JSON_TEST_BITMASK::NONE;
	CHECK( jsonNone.empty() );
	CHECK( jsonNone.get<E_JSON_TEST_BITMASK>() == E_JSON_TEST_BITMASK::NONE );

	CHECK_THROWS_AS( Document::array( { "RED", "PURPLE" } ).get<E_JSON_TEST_BITMASK>(), std::invalid_argument );
	CHECK_THROWS_AS( Document( "RED" ).get<E_JSON_TEST_BITMASK>(), std::invalid_argument );
}

TEST_CASE( "Util::Json::File", "[unit]" )
{
	using VTX::Util::Json::Document;

	const VTX::FilePath dir( "data_test_json" );
	const VTX::FilePath path = dir / "sub" / "test.json";

	Document document;
	document[ "zeta" ]	= 1;
	document[ "alpha" ] = VTX::Vec3f { 1.f, 2.f, 3.f };
	document[ "enum" ]	= E_JSON_TEST::ALPHA;

	VTX::Util::Json::write( path, document );
	REQUIRE( std::filesystem::exists( path ) );

	const Document loaded = VTX::Util::Json::read( path );
	CHECK( loaded == document );
	CHECK( loaded.begin().key() == "zeta" );
	CHECK( loaded.at( "alpha" ).get<VTX::Vec3f>() == VTX::Vec3f { 1.f, 2.f, 3.f } );
	CHECK( loaded.at( "enum" ).get<E_JSON_TEST>() == E_JSON_TEST::ALPHA );

	const VTX::FilePath invalidPath = dir / "invalid.json";
	VTX::Util::Filesystem::writeFile( invalidPath, "{ \"key\": " );
	CHECK_THROWS_AS( VTX::Util::Json::read( invalidPath ), VTX::IOException );

	CHECK_THROWS_AS( VTX::Util::Json::read( dir / "missing.json" ), VTX::IOException );

	std::filesystem::remove_all( dir );
	CHECK( std::filesystem::exists( dir ) == false );
}

TEST_CASE( "Util::Json::Fields", "[unit]" )
{
	using VTX::Util::Json::Document;

	const VTX::FilePath path	 = VTX::Util::Filesystem::getExecutableDir() / "data" / "fields.json";
	const Document		document = VTX::Util::Json::read( path );

	CHECK( VTX::Util::Json::isValueArray( document.at( "charges" ) ) );
	CHECK( VTX::Util::Json::isValueArray( document.at( "ids" ) ) );
	CHECK( VTX::Util::Json::isValueArray( document.at( "labels" ) ) );
	CHECK( VTX::Util::Json::isValueArray( document.at( "mixed" ) ) );
	CHECK( not VTX::Util::Json::isValueArray( document.at( "empty" ) ) );
	CHECK( not VTX::Util::Json::isValueArray( document.at( "matrix" ) ) );
	CHECK( not VTX::Util::Json::isValueArray( document.at( "atoms" ) ) );
	CHECK( not VTX::Util::Json::isValueArray( document.at( "metadata" ) ) );

	CHECK( VTX::Util::Json::isObjectArray( document.at( "atoms" ) ) );
	CHECK( not VTX::Util::Json::isObjectArray( document.at( "charges" ) ) );
	CHECK( not VTX::Util::Json::isObjectArray( document.at( "empty" ) ) );

	const Document & atoms = document.at( "atoms" );
	const std::vector<std::string> expectedFields { "name", "charge", "bfactor", "extra", "occupancy" };
	CHECK( VTX::Util::Json::getObjectFields( atoms ) == expectedFields );
	CHECK( VTX::Util::Json::isValueField( atoms, "charge" ) );
	CHECK( VTX::Util::Json::isValueField( atoms, "occupancy" ) );
	CHECK( not VTX::Util::Json::isValueField( atoms, "extra" ) );
	CHECK( not VTX::Util::Json::isValueField( atoms, "missing" ) );
}

TEST_CASE( "Util::Json::FieldPath", "[unit]" )
{
	using VTX::Util::Json::Document;
	using VTX::Util::Json::FieldPath;

	const VTX::FilePath path	 = VTX::Util::Filesystem::getExecutableDir() / "data" / "fields.json";
	const Document		document = VTX::Util::Json::read( path );

	// Parse.
	const FieldPath charges = VTX::Util::Json::parseFieldPath( "/charges" );
	CHECK( charges.pointer.to_string() == "/charges" );
	CHECK( not charges.key.has_value() );

	const FieldPath atomCharges = VTX::Util::Json::parseFieldPath( "/atoms/*/charge" );
	CHECK( atomCharges.pointer.to_string() == "/atoms" );
	CHECK( atomCharges.key == "charge" );

	const FieldPath rootArray = VTX::Util::Json::parseFieldPath( "/*/charge" );
	CHECK( rootArray.pointer.empty() );
	CHECK( rootArray.key == "charge" );

	CHECK_THROWS_AS( VTX::Util::Json::parseFieldPath( "/atoms/*/a/b" ), VTX::VTXException );
	CHECK_THROWS_AS( VTX::Util::Json::parseFieldPath( "/atoms/*" ), VTX::VTXException );
	CHECK_THROWS( VTX::Util::Json::parseFieldPath( "charges" ) );

	// To string.
	CHECK( VTX::Util::Json::toString( charges ) == "/charges" );
	CHECK( VTX::Util::Json::toString( atomCharges ) == "/atoms/*/charge" );

	const FieldPath escaped { Document::json_pointer( "/atoms" ), "x/y" };
	CHECK( VTX::Util::Json::toString( escaped ) == "/atoms/*/x~1y" );
	CHECK( VTX::Util::Json::parseFieldPath( VTX::Util::Json::toString( escaped ) ).key == "x/y" );

	// Last key.
	CHECK( VTX::Util::Json::getLastKey( charges ) == "charges" );
	CHECK( VTX::Util::Json::getLastKey( atomCharges ) == "charge" );
	CHECK( VTX::Util::Json::getLastKey( VTX::Util::Json::parseFieldPath( "/nested/deep/values" ) ) == "values" );
	CHECK( VTX::Util::Json::getLastKey( VTX::Util::Json::parseFieldPath( "/a~1b" ) ) == "a/b" );
	CHECK( VTX::Util::Json::getLastKey( VTX::Util::Json::parseFieldPath( "" ) ).empty() );

	// Resolve.
	CHECK( VTX::Util::Json::resolve( document, charges ).size() == 3 );
	CHECK( &VTX::Util::Json::resolve( document, atomCharges ) == &document.at( "atoms" ) );
	CHECK( VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/nested/deep/values" ) ).size() == 3 );
	CHECK( VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/a~1b" ) ).size() == 3 );
	CHECK_THROWS_AS(
		VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/missing" ) ), VTX::VTXException
	);
	CHECK_THROWS_AS(
		VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/metadata" ) ), VTX::VTXException
	);
	CHECK_THROWS_AS(
		VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/empty" ) ), VTX::VTXException
	);
	CHECK_THROWS_AS(
		VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/atoms/*/extra" ) ), VTX::VTXException
	);
	CHECK_THROWS_AS(
		VTX::Util::Json::resolve( document, VTX::Util::Json::parseFieldPath( "/charges/*/value" ) ),
		VTX::VTXException
	);

	// Field values.
	const Document & chargeValues = VTX::Util::Json::resolve( document, charges );
	REQUIRE( VTX::Util::Json::getFieldValue( chargeValues[ 1 ], charges.key ) != nullptr );
	CHECK( VTX::Util::Json::getFieldValue( chargeValues[ 1 ], charges.key )->get<double>() == -0.3 );

	const Document & atoms = VTX::Util::Json::resolve( document, atomCharges );
	REQUIRE( VTX::Util::Json::getFieldValue( atoms[ 2 ], atomCharges.key ) != nullptr );
	CHECK( VTX::Util::Json::getFieldValue( atoms[ 2 ], atomCharges.key )->get<double>() == 0.2 );
	CHECK( VTX::Util::Json::getFieldValue( atoms[ 0 ], std::string( "occupancy" ) ) == nullptr );
	REQUIRE( VTX::Util::Json::getFieldValue( atoms[ 2 ], std::string( "occupancy" ) ) != nullptr );
	CHECK( VTX::Util::Json::getFieldValue( atoms[ 2 ], std::string( "occupancy" ) )->get<double>() == 1.0 );
}

TEST_CASE( "Util::Json::FieldRead", "[unit]" )
{
	using VTX::Util::Json::Document;
	using VTX::Util::Json::FieldAnalysis;

	const VTX::FilePath path	 = VTX::Util::Filesystem::getExecutableDir() / "data" / "fields.json";
	const Document		document = VTX::Util::Json::read( path );

	const auto field = []( const std::string_view p_path ) { return VTX::Util::Json::parseFieldPath( p_path ); };

	// Analyze.
	const FieldAnalysis ids = VTX::Util::Json::analyzeField( document, field( "/ids" ) );
	CHECK( ids.allNumbers );
	CHECK( ids.allIntegers );
	CHECK( not ids.allStrings );

	const FieldAnalysis charges = VTX::Util::Json::analyzeField( document, field( "/charges" ) );
	CHECK( charges.allNumbers );
	CHECK( not charges.allIntegers );

	const FieldAnalysis bigIntegers = VTX::Util::Json::analyzeField( document, field( "/bigIntegers" ) );
	CHECK( bigIntegers.allNumbers );
	CHECK( not bigIntegers.allIntegers );

	const FieldAnalysis labels = VTX::Util::Json::analyzeField( document, field( "/labels" ) );
	CHECK( labels.allStrings );
	CHECK( not labels.allNumbers );
	CHECK( not labels.allIntStrings );
	CHECK( not labels.allFloatStrings );

	const FieldAnalysis intStrings = VTX::Util::Json::analyzeField( document, field( "/intStrings" ) );
	CHECK( intStrings.allStrings );
	CHECK( intStrings.allIntStrings );
	CHECK( intStrings.allFloatStrings );

	const FieldAnalysis floatStrings = VTX::Util::Json::analyzeField( document, field( "/floatStrings" ) );
	CHECK( floatStrings.allStrings );
	CHECK( not floatStrings.allIntStrings );
	CHECK( floatStrings.allFloatStrings );

	const FieldAnalysis mixed = VTX::Util::Json::analyzeField( document, field( "/mixed" ) );
	CHECK( not mixed.allNumbers );
	CHECK( not mixed.allStrings );

	const FieldAnalysis atomCharges = VTX::Util::Json::analyzeField( document, field( "/atoms/*/charge" ) );
	CHECK( atomCharges.allNumbers );
	CHECK( not atomCharges.allIntegers );

	const FieldAnalysis occupancy = VTX::Util::Json::analyzeField( document, field( "/atoms/*/occupancy" ) );
	CHECK( not occupancy.allNumbers );
	CHECK( not occupancy.allStrings );

	// Read.
	CHECK( VTX::Util::Json::readField<int>( document, field( "/ids" ) ) == std::vector<int> { 1, 2, 3 } );
	CHECK(
		VTX::Util::Json::readField<float>( document, field( "/ids" ) ) == std::vector<float> { 1.f, 2.f, 3.f }
	);
	CHECK(
		VTX::Util::Json::readField<double>( document, field( "/charges" ) ) == std::vector<double> { 0.1, -0.3, 0.2 }
	);
	CHECK(
		VTX::Util::Json::readField<double>( document, field( "/atoms/*/charge" ) ) == std::vector<double> { 0.1, -0.3, 0.2 }
	);
	CHECK( VTX::Util::Json::readField<int>( document, field( "/intStrings" ) ) == std::vector<int> { 1, 2, 3 } );
	CHECK(
		VTX::Util::Json::readField<double>( document, field( "/floatStrings" ) )
		== std::vector<double> { 1.5, 2.0, -300.0 }
	);
	CHECK(
		VTX::Util::Json::readField<std::string>( document, field( "/mixed" ) )
		== std::vector<std::string> { "1", "a", "null" }
	);
	CHECK(
		VTX::Util::Json::readField<std::string>( document, field( "/atoms/*/occupancy" ) )
		== std::vector<std::string> { "", "", "1.0" }
	);

	CHECK_THROWS_AS( VTX::Util::Json::readField<double>( document, field( "/atoms/*/occupancy" ) ), VTX::VTXException );
	CHECK_THROWS_AS( VTX::Util::Json::readField<int>( document, field( "/labels" ) ), std::invalid_argument );
	CHECK_THROWS_AS( VTX::Util::Json::readField<int>( document, field( "/metadata" ) ), VTX::VTXException );
	CHECK_THROWS_AS( VTX::Util::Json::analyzeField( document, field( "/missing" ) ), VTX::VTXException );
}
