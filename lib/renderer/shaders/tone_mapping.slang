import fullscreen;

// In.
Sampler2D color;

struct Uniforms
{
	uint  mode;
	float exposure;
};

ConstantBuffer<Uniforms> uniforms;

static const uint TONE_MAPPING_NONE		  = 0u;
static const uint TONE_MAPPING_LDR		  = 1u;
static const uint TONE_MAPPING_REINHARD	  = 2u;
static const uint TONE_MAPPING_ACES_FILM  = 3u;
static const uint TONE_MAPPING_UNCHARTED2 = 4u;

[shader( "vertex" )]
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
}

// Tone mapping functions.
float3 reinhard( const float3 p_color )
{
	return p_color / ( float3( 1.f ) + p_color );
}

float3 ACESFilm( const float3 p_x )
{
	const float a = 2.51f;
	const float b = 0.03f;
	const float c = 2.43f;
	const float d = 0.59f;
	const float e = 0.14f;

	return ( p_x * ( a * p_x + b ) ) / ( p_x * ( c * p_x + d ) + e );
}

float3 uncharted2Tonemap( const float3 p_x )
{
	const float A = 0.15f;
	const float B = 0.50f;
	const float C = 0.10f;
	const float D = 0.20f;
	const float E = 0.02f;
	const float F = 0.30f;

	return ( ( p_x * ( A * p_x + C * B ) + D * E ) / ( p_x * ( A * p_x + B ) + D * F ) ) - E / F;
}

// Apply.
float3 toneMap( const float3 p_color )
{
	float3 result = p_color;

	if ( uniforms.mode == TONE_MAPPING_LDR )
	{
	}
	else if ( uniforms.mode == TONE_MAPPING_REINHARD )
	{
		result = reinhard( result );
	}
	else if ( uniforms.mode == TONE_MAPPING_ACES_FILM )
	{
		result = ACESFilm( result );
	}
	else if ( uniforms.mode == TONE_MAPPING_UNCHARTED2 )
	{
		const float WHITE_SCALE = 1.37906424665f;
		result					= uncharted2Tonemap( result ) * WHITE_SCALE;
	}

	return clamp( result, float3( 0.f ), float3( 1.f ) );
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2	 texCoord	= int2( p_fragCoord.xy );
	const float4 inputColor = color.Load( int3( texCoord, 0 ) );
	float3		 result		= inputColor.rgb;

	if ( uniforms.mode != TONE_MAPPING_NONE )
	{
		result = max( result, float3( 0.f ) );
		result *= uniforms.exposure;
		result = toneMap( result );
	}

	return float4( result, inputColor.a );
}
