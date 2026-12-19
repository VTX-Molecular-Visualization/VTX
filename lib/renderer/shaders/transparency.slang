module transparency;

import camera;
import impostor;
import packed_data;
import shading.config;
import shading.lighting;

static const float FRONT_LAYER_TOLERANCE = 1e-4f;

public Sampler2D depth;
public Sampler2D frontDepth;

public struct FrontOutput
{
	public float distance : SV_Target0;
	public float depth : SV_Depth;
};

public struct TransparentOutput
{
	public float4 front : SV_Target0;
	public float4 accumulation : SV_Target1;
	public float  absorbance : SV_Target2;
};

public bool isBehindOpaque( const float3 p_viewPosition, const float2 p_pixel )
{
	return -p_viewPosition.z > depth.Load( int3( int2( p_pixel ), 0 ) ).x;
}

public FrontOutput frontOutput( const float3 p_viewPosition )
{
	FrontOutput output;
	output.distance = -p_viewPosition.z;
	output.depth	= computeDepth( p_viewPosition );
	return output;
}

public TransparentOutput transparentOutput(
	const float3 p_viewPosition,
	const float3 p_normal,
	const float3 p_color,
	const float	 p_opacity,
	const float2 p_pixel
)
{
	UnpackedData data;
	data.viewPosition = p_viewPosition;
	data.normal		  = p_normal;
	data.selected	  = 0u;

	const float3 lightDirection
		= camera.isPerspective == 1u ? normalize( -p_viewPosition ) : float3( 0.f, 0.f, 1.f );
	const float	 lighting  = computeLighting( data, lightDirection );
	const float	 fogFactor = computeFogFactor( -p_viewPosition.z );
	const float3 color	   = lerp( p_color * lighting * shading.colorLight.rgb, shading.colorFog.rgb, fogFactor );

	const float distance = -p_viewPosition.z;
	const float front	 = frontDepth.Load( int3( int2( p_pixel ), 0 ) ).x;

	TransparentOutput output;
	output.front		= float4( 0.f );
	output.accumulation = float4( 0.f );
	output.absorbance	= 0.f;

	if ( abs( distance - front ) <= FRONT_LAYER_TOLERANCE * max( front, 1.f ) )
	{
		output.front = float4( color * p_opacity, p_opacity );
	}
	else
	{
		const float weight = p_opacity * clamp( 3e3f * pow( 1.f - computeDepth( p_viewPosition ), 3.f ), 1e-2f, 3e3f );

		output.accumulation = float4( color * weight, weight );
		output.absorbance	= -log( 1.f - p_opacity );
	}

	return output;
}
