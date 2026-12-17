module impostor;

import camera;

public float computeDepth( const float3 p_viewPosition )
{
	const float4x4 projection = camera.matrixProjection;
	const float	   z		  = projection[ 2 ][ 2 ] * p_viewPosition.z + projection[ 2 ][ 3 ];
	const float	   w		  = projection[ 3 ][ 2 ] * p_viewPosition.z + projection[ 3 ][ 3 ];
	return z / w * 0.5f + 0.5f;
}
