module flat_lighting;

import packed_data;
import shading.lighting;

public struct FlatLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection ) { return 1.f; }
};
