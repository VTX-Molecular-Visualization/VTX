module model;

struct ModelColumns
{
	float4 matrixModelView[ 4 ];
	float4 matrixModelViewInv[ 4 ];
	float4 matrixNormal[ 4 ];
};

public struct Model
{
	public float4x4 matrixModelView;
	public float4x4 matrixModelViewInv;
	public float4x4 matrixNormal;
};

StructuredBuffer<ModelColumns> models;

float4x4 fromColumns( const float4 p_columns[ 4 ] )
{
	return transpose( float4x4( p_columns[ 0 ], p_columns[ 1 ], p_columns[ 2 ], p_columns[ 3 ] ) );
}

public Model loadModel( const uint p_index )
{
	const ModelColumns columns = models[ p_index ];

	Model model;
	model.matrixModelView	 = fromColumns( columns.matrixModelView );
	model.matrixModelViewInv = fromColumns( columns.matrixModelViewInv );
	model.matrixNormal		 = fromColumns( columns.matrixNormal );
	return model;
}
