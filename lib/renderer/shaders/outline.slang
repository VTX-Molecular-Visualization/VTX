import edge_detection;
import fullscreen;
import texture_size;

// In.
Sampler2D color;
Sampler2D depth;
Sampler2D frontDepth;

struct Uniforms
{
	float4 color;
	float  sensitivity;
	uint   thickness;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "vertex" )]
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
}

float surfaceDepth( const int2 p_texCoord )
{
	const int3	texel			 = int3( clamp( p_texCoord, int2( 0 ), textureSize( depth ) - 1 ), 0 );
	const int2	frontTexel		 = min( texel.xy, textureSize( frontDepth ) - 1 );
	const float transparentDepth = frontDepth.Load( int3( frontTexel, 0 ) ).x;
	return transparentDepth > 0.f ? transparentDepth : depth.Load( texel ).x;
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2	 pixel	  = int2( p_fragCoord.xy );
	const float2 texCoord = p_fragCoord.xy / float2( textureSize( depth ) );

	// Get current pixel depth.
	const float depthCenter = surfaceDepth( pixel );

	//
	float halfThicknessFloor = floor( float( uniforms.thickness ) * 0.5f );
	float halfThicknessCeil	 = ceil( float( uniforms.thickness ) * 0.5f );

	// Get cross neighbor depth
	const int2 offsets[ 4 ] = { int2( int( -halfThicknessFloor ), int( -halfThicknessFloor ) ),
								int2( int( -halfThicknessFloor ), int( halfThicknessCeil ) ),
								int2( int( halfThicknessCeil ), int( halfThicknessCeil ) ),
								int2( int( halfThicknessCeil ), int( -halfThicknessFloor ) ) };

	const float4 depthNeighbours = float4( surfaceDepth( pixel + offsets[ 0 ] ),
										   surfaceDepth( pixel + offsets[ 1 ] ),
										   surfaceDepth( pixel + offsets[ 2 ] ),
										   surfaceDepth( pixel + offsets[ 3 ] ) );

	// Roberts cross operator for edge detection.
	const float edgeDepth = robertsCross( depthNeighbours ) * 100.f;

	// Compute threshold.
	const float depthThreshold = ( 1.f / uniforms.sensitivity ) * depthCenter; // max( 1.f, depthCenter );

	// Apply outline if edge depth is greater than threshold.
	return edgeDepth > depthThreshold ? uniforms.color : color.Sample( texCoord );
}
