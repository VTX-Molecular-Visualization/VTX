import texture_size;

// In.
Sampler2D color;
Sampler2D depth;

struct Uniforms
{
	float4 color;
	float  sensitivity;
	uint   thickness;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const float2 textSize = float2( textureSize( depth ) );
	const float2 texCoord = p_fragCoord.xy / textSize;

	// Get current pixel depth.
	const float depthCenter = depth.SampleBias( texCoord, 0.f ).x;

	//
	float halfThicknessFloor = floor( float( uniforms.thickness ) * 0.5f );
	float halfThicknessCeil	 = ceil( float( uniforms.thickness ) * 0.5f );

	// Get cross neighbor depth
	const int2 offsets[ 4 ] = { int2( int( -halfThicknessFloor ), int( -halfThicknessFloor ) ),
								int2( int( -halfThicknessFloor ), int( halfThicknessCeil ) ),
								int2( int( halfThicknessCeil ), int( halfThicknessCeil ) ),
								int2( int( halfThicknessCeil ), int( -halfThicknessFloor ) ) };

	const float4 depthNeighbours = float4( depth.Sample( texCoord + float2( offsets[ 0 ] ) / textSize ).x,
										   depth.Sample( texCoord + float2( offsets[ 1 ] ) / textSize ).x,
										   depth.Sample( texCoord + float2( offsets[ 2 ] ) / textSize ).x,
										   depth.Sample( texCoord + float2( offsets[ 3 ] ) / textSize ).x );

	// Compute depth difference in cross: no need abs because squared for edge depth.
	const float depthDiff0 = depthNeighbours.x - depthNeighbours.z;
	const float depthDiff1 = depthNeighbours.y - depthNeighbours.w;

	// Roberts cross operator for edge detection.
	const float edgeDepth = sqrt( depthDiff0 * depthDiff0 + depthDiff1 * depthDiff1 ) * 100.f;

	// Compute threshold.
	const float depthThreshold = ( 1.f / uniforms.sensitivity ) * depthCenter; // max( 1.f, depthCenter );

	// Apply outline if edge depth is greater than threshold.
	return edgeDepth > depthThreshold ? uniforms.color : color.Sample( texCoord );
}
