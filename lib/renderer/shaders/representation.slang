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
};

public StructuredBuffer<Representation> representations;
