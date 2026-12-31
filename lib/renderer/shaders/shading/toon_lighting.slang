module toon_lighting;

import packed_data;
import shading.config;
import shading.lighting;

public struct ToonLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{
		const float intensity = dot( p_data.normal, p_lightDirection );
		float		lighting  = 1.f;

		for ( uint i = 0; i < shading.toonSteps; ++i )
		{
			const float range = float( i + 1 ) / float( shading.toonSteps );
			if ( intensity < range )
			{
				lighting = range;
				break;
			}
		}
		return lighting;
	}
};
