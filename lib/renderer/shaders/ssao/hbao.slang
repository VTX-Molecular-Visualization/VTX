import constant;
import fullscreen;
import ssao.common;
import texture_size;

// hbao SSAO

static const float BIAS		  = 0.01f * PI / 180.f;
static const int   NUM_DIR	  = 4;
static const int   NUM_SAMPLE = 4;
static const float threshold  = 20.f;

// Directions to integrate in
static const float2 dXs[ 4 ] = { float2( 1.f, 0.f ), float2( -1.f, 0.f ), float2( 0.f, 1.f ), float2( 0.f, -1.f ) };

// different radii to sample
static const float radii[ 4 ] = { 5.f, 10.f, 15.f, 20.f };

int2 depthTexCoord( const float2 p_texCoord )
{ return clamp( int2( p_texCoord ), int2( 0 ), textureSize( depth ) - int2( 1 ) ); }

struct HorizonBasedAmbientOcclusion : IAmbientOcclusion
{
	static float compute( const int2 p_texPos )
	{
		// Get current pixel, screen space coordinates
		int2 texPos = depthTexCoord( float2( p_texPos ) );

		// get depth current pixel
		float depthCenter = -depth.Load( int3( texPos, 0 ) ).x;

		const float3 position = float3( float( texPos.x ), float( texPos.y ), depthCenter );

		// TODO :  Adapt radius wrt depth: the deeper the fragment is, the smaller the radius is.
		const float radius = 80.f / depthCenter;

		// initialise la valeur d'occlusion
		float sphereOcclusion = 0.f;

		// calculate random rotation matrix based on noise
		float2	 jitter = sampleNoise( texPos ).xy;
		float	 angle	= jitter.x;
		float2x2 rot	= float2x2( cos( angle ), -sin( angle ), sin( angle ), cos( angle ) );

		for ( int i = 0; i < NUM_DIR; i++ )
		{
			// Calculate pixel tangent

			// get very close sample in screen space
			float2 dX = mul( dXs[ i ], rot );

			const int2 tangentTexPos = depthTexCoord( position.xy + dX );
			float	   depthdX		 = -depth.Load( int3( tangentTexPos, 0 ) ).x;
			// tangent vector
			float3 dXPosVec3 = float3( float2( tangentTexPos ) - position.xy, depthdX - depthCenter );

			float angleTan = atan( dXPosVec3.z / length( dXPosVec3.xy ) );
			float sinTan   = sin( angleTan + BIAS );

			float maxAngle = 0.f;

			// TODO normalize le pixel pour calculer ta tangente avant de faire quoi que ce soit d'autre
			for ( int j = 0; j < NUM_SAMPLE; j++ )
			{
				// get sample position in screen space
				const int2	 sampleTexPos = depthTexCoord( radius * radii[ j ] * dX + position.xy );
				const float2 samplePos	  = float2( sampleTexPos );
				float		 depthSample  = -depth.Load( int3( sampleTexPos, 0 ) ).x;

				float3 samplePosVec3 = float3( ( samplePos.x ), ( samplePos.y ), depthSample ) - position;

				float horizAngle = atan( samplePosVec3.z / length( samplePosVec3 ) );

				if ( horizAngle >= maxAngle && abs( samplePosVec3.z ) < threshold )
				{
					maxAngle = horizAngle;
				}
			}

			sphereOcclusion += ( sin( maxAngle ) - sinTan ) * 0.25f; // divided by 4
		}

		sphereOcclusion = clamp( sphereOcclusion, 0.f, 1.f );

		return 1.f - sphereOcclusion;
	}
};

[shader( "vertex" )]
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
}

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	return ambientOcclusion<HorizonBasedAmbientOcclusion>( p_fragCoord );
}
