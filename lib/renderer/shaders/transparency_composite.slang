import fullscreen;

Sampler2D color;
Sampler2D front;
Sampler2D accumulation;
Sampler2D absorbance;

[shader( "vertex" )]
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int3	 texCoord	   = int3( int2( p_fragCoord.xy ), 0 );
	const float4 opaque		   = color.Load( texCoord );
	const float4 frontLayer	   = front.Load( texCoord );
	const float4 sum		   = accumulation.Load( texCoord );
	const float	 transmittance = exp( -absorbance.Load( texCoord ).x );
	const float3 average	   = sum.rgb / max( sum.a, 1e-5f );

	const float3 behindColor = lerp( average, opaque.rgb, transmittance );
	const float	 behindAlpha = lerp( 1.f, opaque.a, transmittance );

	const float	 frontAlpha = min( frontLayer.a, 1.f );
	const float3 frontColor = frontLayer.rgb * ( frontAlpha / max( frontLayer.a, 1e-5f ) );

	return float4( frontColor + ( 1.f - frontAlpha ) * behindColor, frontAlpha + ( 1.f - frontAlpha ) * behindAlpha );
}
