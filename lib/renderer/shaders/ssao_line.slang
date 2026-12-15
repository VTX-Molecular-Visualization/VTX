// line integration like SSAO

// In.
Sampler2D<uint4> packedData;
Sampler2D		 noise;
Sampler2D		 depth;

struct Uniforms
{
	float intensity;
	float radius;
	float scale;
};

ConstantBuffer<Uniforms> uniforms;

static const int noiseTextureSize = 64;

// échantillons
static const float2 aoKernel[ 16 ] = { float2( 0.32445664f, -0.46387565f ), float2( 0.81621681f, -0.14990926f ),
									   float2( -0.1438048f, 0.76429324f ),	float2( -0.72922218f, -0.09745927f ),
									   float2( 0.4227899f, 0.59662847f ),	float2( 0.10553416f, -0.76803416f ),
									   float2( 0.770926f, 0.25649906f ),	float2( 0.37228354f, 0.1666603f ),
									   float2( 0.13110044f, 0.29125743f ),	float2( 0.15852943f, 0.71677565f ),
									   float2( -0.33342448f, -0.23021528f ), float2( 0.07961414f, -0.00439711f ),
									   float2( 0.15623727f, -0.53913641f ), float2( -0.3244394f, 0.17778365f ),
									   float2( -0.78266549f, 0.37232542f ), float2( 0.92002305f, -0.18765742f ) };

// longueur des "tubes"
/* const float[16] sampleWidths = float[16](
 // 2*sqrt(1-(x^2+y^2))
	1.6486931439597876,
	1.1159163688839602,
	1.2572605471262712,
	1.3546020771898228,
	1.3642333629288579,
	1.2633068840203099,
	1.165986849296459 ,
	1.8260660543112157,
	1.8952380141495444,
	1.3580884895806002,
	1.8284737220848768,
	1.9936321167784465,
	1.6552001040467705,
	1.8580980071741682,
	0.9976141902169144,
	0.6880182573298848
); */

static const float sampleWidthsInv[ 16 ] = {
	// 1/(2*sqrt(1-(x^2+y^2)))
	0.6065410071386762f, 0.8961245016955085f, 0.7953800843315306f, 0.7382241743453847f,
	0.7330124208757883f, 0.7915733007150487f, 0.8576426060065658f, 0.54762531598409f,
	0.5276382135299945f, 0.7363290445888516f, 0.5469042228617713f, 0.501597055737606f,
	0.6041565594124342f, 0.5381847438288896f, 1.002391515484124f,  1.4534498021620508f
};
// volume des "tubes"
static const float sphereWeights[ 16 ] = { 0.08199816f, 0.04796015f, 0.06610754f, 0.07372611f,
										   0.04887164f, 0.06656264f, 0.04354735f, 0.06565534f,
										   0.05898782f, 0.04020759f, 0.11841025f, 0.04410694f,
										   0.05093445f, 0.08576653f, 0.05302658f, 0.01034299f };

// volume du tube central
static const float centerWeight = 0.04378792f;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	// Get current pixel, screen space coordinates
	int2 texPos = int2( p_fragCoord.xy * uniforms.scale );

	// get depth current pixel
	float depthCenter = depth.Load( int3( texPos, 0 ) ).x;

	// Adapt radius wrt depth: the deeper the fragment is, the larger the radius is.
	const float radius = 500.f / depthCenter;

	// on considère que le centre de la sphère est à 50% cachée
	float sphereOcclusion = 0.5f * centerWeight;

	// calculate random rotation matrix based on noise
	float	 angle = noise.Sample( float2( texPos ) / float( noiseTextureSize ) ).x;
	float2x2 rot   = float2x2( cos( angle ), -sin( angle ), sin( angle ), cos( angle ) );

	for ( int i = 0; i < 16; i++ )
	{
		// get sample position in screen space
		int2 samplePos_frag = int2( radius * mul( aoKernel[ i ], rot ) + float2( texPos ) );

		// get depth (normalisée et pas linéaire)
		float sampleDepth = depth.Load( int3( samplePos_frag, 0 ) ).x;

		// measure ao on the line,
		// width not scaled because comparing normalized values
		float diff = ( depthCenter - sampleDepth ) * sampleWidthsInv[ i ];

		float tubeOcclusion = 0.5f + diff;
		// length of line in sphere that is occluded,
		// if behind, reduces occlusion percentage

		// if outside sphere do not include the value
		tubeOcclusion = clamp( tubeOcclusion, 0.f, 1.f );
		// weighted mean
		tubeOcclusion *= sphereWeights[ i ];

		// add to sphere occlusion, value is between 0 and 1
		sphereOcclusion += tubeOcclusion;
	}

	// remove anything under 0.5 and normalize between 1 and 0.
	sphereOcclusion = ( sphereOcclusion - 0.5f ) * 2.f;
	sphereOcclusion = clamp( sphereOcclusion, 0.f, 1.f );

	return pow( 1.0f - sphereOcclusion, uniforms.intensity );
}
