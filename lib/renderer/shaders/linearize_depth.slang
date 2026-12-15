struct Camera
{
	float4x4 matrixView;
	float4x4 matrixProjection;
	float4x4 matrixViewInv;
	float4x4 matrixViewInvTrans;
	float3	 cameraPosition;
	float4	 cameraClipInfos;
	int2	 resolution;
	int2	 mousePosition;
	uint	 isCameraPerspective;
	float	 cameraTanHalfFov;
};

[[vk::binding( 15 )]]
ConstantBuffer<Camera> uniformsCamera;

[[vk::binding( 0 )]]
Sampler2D inTextureDepth;

struct VertexOutput
{
	float4 position : SV_Position;
};

[shader( "vertex" )]
VertexOutput vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION )
{
	VertexOutput output;
	output.position = float4( inPosition, 1.f );
	return output;
}

float linearizeDepth( const float4 p_clipInfo, const float p_depth )
{
	if ( uniformsCamera.isCameraPerspective == 1 )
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
	return linearizeDepth( uniformsCamera.cameraClipInfos, inTextureDepth.Load( int3( int2( p_fragCoord.xy ), 0 ) ).x );
}
