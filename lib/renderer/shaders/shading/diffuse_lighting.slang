module diffuse_lighting;

import packed_data;
import shading.lighting;

public struct DiffuseLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{ return max( dot( p_data.normal, p_lightDirection ), 0.f ); }
};
