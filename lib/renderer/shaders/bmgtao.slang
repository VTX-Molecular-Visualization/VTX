import camera;
import packed_data;

// Uniforms and textures
Sampler2D<uint4> packedData;
Sampler2D		 noise;
Sampler2D		 depth;
Sampler2D		 color;
static const int noiseTextureSize = 64;

// Output variables
struct FragmentOutput
{
	[[vk::location( 0 )]] float	 ambientOcclusion : SV_Target0;
	[[vk::location( 2 )]] float4 color			  : SV_Target2;
};

// Uniform block for SSAO parameters
struct Uniforms
{
	float intensity;
	float radius; // 10 is a pretty good value
	float scale;
};

ConstantBuffer<Uniforms> uniforms;

// Constants
static const float T	   = 1.f; // Thickness of samples
static const float PI	   = 3.14159265359f;
static const float HALF_PI = 1.57079632679f;
static const float PI_INV  = 0.31830988618f;

static const int   number_sectors = 32; // uint is 32 bits
static const float NUMSECTORSINV  = 1.0f / float( number_sectors );

static const int   NUM_STEPS = 5;
static const float stepSize	 = 1.0f * 0.2f; // 1/ number of samples on a ray

static const int	NUM_DIRECTIONS				= 3;
static const float	NUMDIR_inv					= 1.0f / ( float( NUM_DIRECTIONS ) );
static const float3 directions[ NUM_DIRECTIONS ] = { float3( 1.0f, 0.0f, 0.0f ),
													 float3( 0.0f, 1.0f, 0.0f ),
													 float3( 1.0f, 1.0f, 0.0f ) };
static float4		localIllumination;

static uint globalOccludedBitfield;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

[shader( "fragment" )]
FragmentOutput fragmentMain( float4 p_fragCoord : SV_Position )
{
	localIllumination = float4( 0.0f );
	// Get the texture position from the fragment coordinates
	const int2 texPos	   = int2( p_fragCoord.xy * uniforms.scale );
	globalOccludedBitfield = 0u;
	// Get view position from data
	const UnpackedData data	  = unpackData( packedData, texPos );
	const float3	   pos	  = data.viewPosition;
	const float3	   normal = normalize( data.normal );

	// Get a random vector from the noise texture
	const float3 randomVec = normalize( noise.Sample( float2( texPos ) / float( noiseTextureSize ) ).xyz );

	float integral = 0.f;
	// TBN with gram schmidt
	const float3	tangent	  = normalize( randomVec - normal * dot( randomVec, normal ) );
	const float3	bitangent = cross( normal, tangent );
	const float3x3 TBN		  = float3x3( tangent, bitangent, normal );
	const float3	V		  = -normalize( pos );

	// compute radius
	float radius = 10.f;

	// Loop through the number of directions to calculate occlusion
	for ( int i = 0; i < NUM_DIRECTIONS; i++ )
	{
		globalOccludedBitfield = 0u;
		// Rotate the direction vector randomly
		float3 direction = mul( directions[ i ], TBN );
		direction		 = normalize( direction );

		// Calculate the slice normal and center
		float3 sliceNormal = normalize( cross( direction, V ) );

		// Get the visibility for the current direction, updates global occluded bitfield
		getVisibility( pos, direction, radius, normal, V );

		// Accumulate the occlusion integral
		integral += float( countbits( globalOccludedBitfield ) ) * NUMSECTORSINV;
	}

	// Average the occlusion integral over the number of directions
	integral *= NUMDIR_inv;
	// Output the ambient occlusion value
	FragmentOutput output;
	output.ambientOcclusion = pow( 1.0f - integral, uniforms.intensity );
	output.color			= 2.f * localIllumination * NUMDIR_inv;
	return output;
}

// get bitmask for a sample
uint getBitMaskSample( const float minHoriz, const float maxHoriz )
{
	int	 startBit	= int( floor( minHoriz * number_sectors * PI_INV ) );
	int	 horizAngle = int( ceil( ( maxHoriz - minHoriz ) * number_sectors * PI_INV ) );
	uint angleBit	= ( 1u << uint( horizAngle ) ) - 1u;
	return angleBit << uint( startBit );
}

// Function to update the occlusion sectors
void updateSectors( const float minHoriz, const float maxHoriz )
{
	// get bitmask for a sample
	uint currentBitfield = getBitMaskSample( minHoriz, maxHoriz );
	// update the global bitfield
	globalOccludedBitfield = uint( globalOccludedBitfield | currentBitfield );
}

// Function to calculate visibility along a direction
void getVisibility( float3 position, float3 direction, float radius, float3 projectedNormal, float3 V )
{
	// Vector pointing from the sample position to the view position

	// Loop through the samples along the direction
	for ( int i = -NUM_STEPS; i < NUM_STEPS; i++ )
	{
		if ( i == 0 )
		{
			continue;
		}
		// Calculate the sample position along the direction

		float2 samplePos = ( position.xyz + radius * float( i ) * stepSize * direction.xyz ).xy;
		// Project the sample position to screen space
		float4 offset = mul( camera.matrixProjection, float4( samplePos, position.z, 1.f ) );
		offset.xy	  = offset.xy / offset.w;
		offset.xy	  = offset.xy * 0.5f + 0.5f;

		// Get the depth value at the sample position
		float  samplePosFrontDepth = depth.SampleBias( offset.xy, 0.f ).x;
		float3 samplePosFront	   = float3( samplePos.xy, samplePosFrontDepth );
		// Calculate the vector from the sample position to position
		// z is a sum because position.z is negative, and samplePosFrontDepth is positive (depth buffer is positive,
		// data is negative)

		// TODO WHY IS THIS A NEGATIVE SIGN IN FRONT
		float3 horizVec = float3( ( samplePos - position.xy ), max( 0.f, -position.z - samplePosFrontDepth ) );

		// compute occlusion
		float3 horizVecBack = horizVec - T * V;
		horizVecBack.z		= max( horizVecBack.z, 0.0f );

		horizVec	 = normalize( horizVec );
		horizVecBack = normalize( horizVecBack );

		float2 frontBackHoriz = float2( dot( horizVec, direction ), dot( horizVecBack, direction ) );
		frontBackHoriz		  = float2( acos( frontBackHoriz.x ), acos( frontBackHoriz.y ) );

		// frontBackHoriz = vec2(fastAcos(frontBackHoriz.x), fastAcos(frontBackHoriz.y));
		//  Ensure the angles are in the correct order
		if ( frontBackHoriz.x > frontBackHoriz.y )
		{
			frontBackHoriz = float2( frontBackHoriz.y, frontBackHoriz.x );
		}

		// compute indirect lighting
		float3 normal_sample = getNormal( samplePosFront );
		float4 sampleColor	 = color.SampleBias( offset.xy, 0.f );
		uint   bitmask		 = getBitMaskSample( frontBackHoriz.x, frontBackHoriz.y );
		float  unoccluded	 = float( countbits( bitmask & ( ~globalOccludedBitfield ) ) ) * NUMSECTORSINV;
		localIllumination
			+= sampleColor * unoccluded * abs( dot( horizVec, projectedNormal ) * dot( horizVec, -normal_sample ) );

		updateSectors( frontBackHoriz.x, frontBackHoriz.y );
	}

	// Return the updated occlusion bitfield
}

float3 getNormal( float3 position ) { return normalize( cross( ddx( position ), ddy( position ) ) ); }

float fastAcos( float x )
{
	float negate = float( x < 0 );
	x			 = abs( x );
	float ret	 = -0.0187293f;
	ret			 = ret * x;
	ret			 = ret + 0.0742610f;
	ret			 = ret * x;
	ret			 = ret - 0.2121144f;
	ret			 = ret * x;
	ret			 = ret + 1.5707288f;
	ret			 = ret * sqrt( 1.0f - x );
	ret			 = ret - 2 * negate * ret;
	return negate * 3.14159265358979f + ret;
} // TODO i don't think it's worth it
