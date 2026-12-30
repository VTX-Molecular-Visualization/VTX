module representation;

import chemdb.atom;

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

public float sphereRadius( const Representation p_representation, const uint p_symbol )
{
	return p_representation.isRadiusSphereFixed != 0u ? p_representation.radiusSphereFixed
													  : getVdwRadius( p_symbol ) + p_representation.radiusSphereAdd;
}

public bool isTransparent( const float p_opacity )
{
	return p_opacity < 1.f;
}

public bool isInPass( const float p_opacity, const bool p_transparentPass )
{
	return isTransparent( p_opacity ) == p_transparentPass;
}
