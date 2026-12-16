module camera;

public struct Camera
{
	public float4x4 matrixView;
	public float4x4 matrixProjection;
	public float4x4 matrixViewInv;
	public float4x4 matrixViewInvTrans;
	public float3	position;
	public float4	clipInfos;
	public int2		resolution;
	public int2		mousePosition;
	public uint		isPerspective;
	public float	tanHalfFov;
};

public ConstantBuffer<Camera> camera;
