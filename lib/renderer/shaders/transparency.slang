module transparency;

import impostor;
import packed_data;
import shading.surface;

static const float FRONT_LAYER_TOLERANCE = 1e-4f;
static const float MIN_DISTANCE			 = 1e-4f;
static const float MAX_BEHIND_COLOR		 = 16.f;

static const float FRONT_REFLECTION_BOOST  = 1.f;
static const float BEHIND_REFLECTION_BOOST = 0.f;

public Sampler2D depth;
public Sampler2D frontDepth;

public struct FrontOutput
{
	public float distance : SV_Target0;
	public uint2 id : SV_Target1;
	public float depth : SV_Depth;
};

public struct TransparentOutput
{
	public float4 front : SV_Target0;
	public float4 accumulation : SV_Target1;
	public float  absorbance : SV_Target2;
	public float  selection : SV_Target3;
};

// Check if viewpos is behind opaque using depth buffer.
public bool isBehindOpaque( const float3 p_viewPosition, const float2 p_pixel )
{
	return -p_viewPosition.z > depth.Load( int3( int2( p_pixel ), 0 ) ).x;
}

// Output for front transparent data.
public FrontOutput frontOutput( const float3 p_viewPosition, const uint2 p_id )
{
	FrontOutput output;
	output.distance = -p_viewPosition.z;
	output.id		= p_id;
	output.depth	= computeDepth( p_viewPosition );
	return output;
}

// Premultiply a color by its opacity.
float3 premultipliedColor( const SurfaceLighting p_lighting, const float p_opacity, const float p_reflectionBoost )
{
	// Custom reflection boost based on metallic value (PBR).
	const float boost = p_reflectionBoost * ( 1.f - p_lighting.metallic );
	return p_lighting.base * p_opacity + p_lighting.reflection * lerp( p_opacity, 1.f, boost );
}

// Output for transparent data.
public TransparentOutput transparentOutput<S : ISurface>(
	const float3 p_viewPosition,
	const float3 p_normal,
	const float3 p_color,
	const float	 p_opacity,
	const uint	 p_selected,
	const float2 p_pixel
)
{
	UnpackedData data;
	data.viewPosition = p_viewPosition;
	data.normal		  = p_normal;
	data.selected	  = p_selected;

	const SurfaceLighting lighting = surfaceLighting<S>( data, p_color, 1.f );

	const float distance = -p_viewPosition.z;
	const float front	 = frontDepth.Load( int3( int2( p_pixel ), 0 ) ).x;

	TransparentOutput output;
	output.front		= float4( 0.f );
	output.accumulation = float4( 0.f );
	output.absorbance	= 0.f;
	output.selection	= p_selected != 0u ? 1.f / max( distance, MIN_DISTANCE ) : 0.f;

	if ( abs( distance - front ) <= FRONT_LAYER_TOLERANCE * max( front, 1.f ) )
	{
		output.front = float4( premultipliedColor( lighting, p_opacity, FRONT_REFLECTION_BOOST ), p_opacity );
	}
	else
	{
		// Weight contribution based on depth.
		const float	 weight = clamp( 3e2f * pow( 1.f - computeDepth( p_viewPosition ), 3.f ), 1e-3f, 3e2f );
		const float3 color
			= min( premultipliedColor( lighting, p_opacity, BEHIND_REFLECTION_BOOST ), float3( MAX_BEHIND_COLOR ) );

		// Accumulation.
		output.accumulation = float4( color, p_opacity ) * weight;
		// Absorbance.
		output.absorbance	= -log( 1.f - p_opacity );
	}

	return output;
}
