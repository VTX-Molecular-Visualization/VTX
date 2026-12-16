module model;

public struct Model
{
	public float4x4 matrixModelView;
	public float4x4 matrixModelViewInv;
	public float4x4 matrixNormal;
};

StructuredBuffer<Model> models;

public Model loadModel( const uint p_index )
{
	return models[ p_index ];
}
