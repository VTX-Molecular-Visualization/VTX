module surface;

import camera;
import packed_data;
import shading.config;
import shading.lighting;

public struct SurfaceLighting
{
	public float3 base;
	public float3 reflection;
	public float  metallic;
};

public interface ISurface
{
	static SurfaceLighting compute(
		const UnpackedData p_data,
		const float3	   p_color,
		const float3	   p_lightDirection,
		const float		   p_ambientOcclusion
	);
};

public struct BasicSurface<L : ILighting> : ISurface
{
	public static SurfaceLighting compute(
		const UnpackedData p_data,
		const float3	   p_color,
		const float3	   p_lightDirection,
		const float		   p_ambientOcclusion
	)
	{
		SurfaceLighting lighting;
		lighting.base
			= p_color * p_ambientOcclusion * L.compute( p_data, p_lightDirection ) * shading.colorLight.rgb;
		lighting.reflection = float3( 0.f );
		lighting.metallic	= 0.f;
		return lighting;
	}
};

public SurfaceLighting surfaceLighting<S : ISurface>(
	const UnpackedData p_data,
	const float3	   p_color,
	const float		   p_ambientOcclusion
)
{
	// Use camera as light.
	const float3 lightDirection
		= camera.isPerspective == 1u ? normalize( -p_data.viewPosition ) : float3( 0.f, 0.f, 1.f );

	SurfaceLighting lighting = S.compute( p_data, p_color, lightDirection, p_ambientOcclusion );

	// Apply fog.
	const float fogFactor = computeFogFactor( -p_data.viewPosition.z );
	lighting.base		  = lerp( lighting.base, shading.colorFog.rgb, fogFactor );
	lighting.reflection *= 1.f - fogFactor;
	return lighting;
}
