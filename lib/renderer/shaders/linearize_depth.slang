import camera;
import fullscreen;

Sampler2D depth;

struct VertexOutput
{
	float4 position : SV_Position;
};

[shader( "vertex" )]
VertexOutput vertexMain( const uint p_vertexId : SV_VertexID )
{
	VertexOutput output;
	output.position = fullscreenPosition( p_vertexId );
	return output;
}

float linearizeDepth( const float4 p_clipInfo, const float p_depth )
{
	if ( camera.isPerspective == 1 )
	{
		// Perspective: ( zNear * zFar ) / ( zFar - depth * ( zFar - zNear ) ).
		return p_clipInfo[ 0 ] / ( p_clipInfo[ 1 ] - p_depth * p_clipInfo[ 2 ] );
	}
	else
	{
		// Ortho: depth * (zFar - zNear) + zNear.
		return p_depth * p_clipInfo[ 2 ] + p_clipInfo[ 3 ];
	}
}

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	return linearizeDepth( camera.clipInfos, depth.Load( int3( int2( p_fragCoord.xy ), 0 ) ).x );
}
