module representation;

public struct Representation
{
	public float radiusSphereFixed;
	public float radiusSphereAdd;
	public uint	 isRadiusSphereFixed;
	public float radiusCylinder;
	public uint	 cylinderColorBlendingMode;
	public uint	 ribbonColorBlendingMode;
	public float sesProbeRadius;
	public uint	 sesMaxProbeNeighborNb;
	public float sphereOpacity;
	public float cylinderOpacity;
	public float ribbonOpacity;
	public float sesOpacity;
};

public StructuredBuffer<Representation> representations;

public static const float4 CULLED_POSITION = float4( 2.f, 2.f, 2.f, 1.f );

public bool isTransparent( const float p_opacity )
{
	return p_opacity < 1.f;
}

public bool isInPass( const float p_opacity, const bool p_transparentPass )
{
	return isTransparent( p_opacity ) == p_transparentPass;
}
