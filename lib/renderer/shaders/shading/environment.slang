module environment;

import shading.config;

public SamplerCube environment;

// Rotate env.
public float3 rotateEnvironmentDirection( float3 p_direction )
{
	const float cosine = cos( shading.environmentRotation );
	const float sine   = sin( shading.environmentRotation );
	p_direction.xz	   = mul( p_direction.xz, float2x2( cosine, -sine, sine, cosine ) );

	return p_direction;
}
