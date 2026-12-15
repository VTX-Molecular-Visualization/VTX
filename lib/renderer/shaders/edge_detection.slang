module edge_detection;

public float robertsCross( const float4 p_neighbours )
{
	// Compute depth difference in cross: no need abs because squared for edge depth.
	const float depthDiff0 = p_neighbours.x - p_neighbours.z;
	const float depthDiff1 = p_neighbours.y - p_neighbours.w;

	return sqrt( depthDiff0 * depthDiff0 + depthDiff1 * depthDiff1 );
}
