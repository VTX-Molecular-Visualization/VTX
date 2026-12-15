// based on mcguire 2012 alchemyAO SAO

import camera;
import packed_data;
import texture_size;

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

static const int kernelSize = 9;

static const int noiseTextureSize = 64;

static const float projScale = 500.f;
// how many pixels a 1m size 1m away from the camera is.  Or 500

static const float BIAS = 0.04f;
//	avoid self occlusion
static const int NUM_SPIRAL_TURNS = 7;

static float  radius; // good value 4.0f
static float4 projInfo;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

void defProjInfo()
{
	const float2   wh = float2( camera.resolution );
	const float4x4 P  = camera.matrixProjection;
	projInfo		  = float4( -2.0f / ( wh.x * P[ 0 ][ 0 ] ),
						-2.0f / ( wh.y * P[ 1 ][ 1 ] ),
						( 1.0f - P[ 2 ][ 0 ] ) / P[ 0 ][ 0 ],
						( 1.0f + P[ 2 ][ 1 ] ) / P[ 1 ][ 1 ] );
}

float reconstructZDepth( float z )
{
	const float4 nf = camera.clipInfos;
	//  _near * _far, _far, _far - _near, _near
	//  (near*far)/ ((near-far)*z + far)
	return ( nf.x ) / ( ( -nf.z ) * z + nf.y );
} // compute clipped depth

float3 reconstructCSPosition( float2 S, float z )
{
	return float3( ( S.xy * projInfo.xy + projInfo.zw ) * z, z );
} // compute clip space position using projection matrix-based coefficients

float2 tapLocation( int index, float angleSpin )
{
	float alpha = float( index ) + 0.5f * ( 1.0f / float( kernelSize ) );
	float angle = alpha * float( ( NUM_SPIRAL_TURNS ) * 6.283f ) + angleSpin;

	return float2( cos( angle ), sin( angle ) );
} // get rotation unitary vector

float3 offset( int2 ssC, float2 offsetVect, float ssR )
{
	int2 ssP = int2( ssR * offsetVect ) + ssC;
	ssP		 = clamp( ssP, int2( 0 ), textureSize( depth ) - int2( 1 ) );
	float3 offsetPos;

	offsetPos.z = -depth.Load( int3( ssP, 0 ) ).x;

	offsetPos = reconstructCSPosition( float2( ssP ) + float2( 0.5f, 0.5f ), offsetPos.z );

	return offsetPos;
} // given a unitary vector, a radius and the current point, calculate screen space sample

float computeAO( int2 ssC, float3 C, float3 n_C, float ssDiskRadius, int tapIndex, float randomRotation )
{
	float2 offset_unit = tapLocation( tapIndex, randomRotation );

	float alpha = float( tapIndex + 0.5f ) * ( 1.0f / float( kernelSize ) );
	float ssR	= ssDiskRadius * alpha;

	float3 Q = offset( ssC, offset_unit, ssR * float( tapIndex + 1 ) / float( kernelSize ) );
	float3 v = Q - C;

	float vv = dot( v, v );
	float vn = dot( v, n_C );

	const float epsilon = 0.01f; // avoid division by zero
	float		f		= max( radius * radius - vv, 0.0f );

	return f * f * f * max( ( vn - BIAS ) / ( epsilon + vv ), 0.f );

} // compute ao coefficient contributed by sample k= tapIndex

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	// define constants
	radius = uniforms.radius;
	defProjInfo();

	const int2 texPos = int2( p_fragCoord.xy * uniforms.scale );

	const UnpackedData data = unpackData( packedData, texPos );

	const float3 pos = data.viewPosition;
	if ( pos.z == 0.f )
	{
		return 1.f;
	}
	const float3 normal_pos = normalize( data.normal );

	float2		randomAngle	   = normalize( noise.Sample( float2( texPos ) / float( noiseTextureSize ) ).xy );
	const float rotation_angle = 2.0f * 3.1415f * randomAngle.x + randomAngle.y * float( texPos.x );

	const float projScale = 400.f;
	const float radiusSS  = -projScale * radius / pos.z;

	float ao = 0.f;

	for ( int i = 0; i < kernelSize; ++i )
	{
		ao += computeAO( texPos, pos, normal_pos, radiusSS, i, rotation_angle );
	}
	float temp = radius * radius * radius;

	ao /= temp * temp;

	ao = max( 400.f * ao, 0.f );

	// sigma = scale intensity
	const float SIGMA = 5.0f;
	return exp( -ao * uniforms.intensity * SIGMA / float( kernelSize ) );
}
