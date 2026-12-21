import camera;
import draw_record;
import model;
import ses.sesdf.common;

//#define SHOW_IMPOSTORS

StructuredBuffer<uint2>	 convexPatchElements;
StructuredBuffer<float4> sesSectors;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewImpostorPosition;
	nointerpolation float4	viewAtom;
	nointerpolation uint2	elements;
	nointerpolation uint	model;
	nointerpolation float3	color;
	nointerpolation uint	selected;
};

[shader( "vertex" )]
VertexOutput vertexMain(
	const uint p_vertexId : SV_VertexID,
	const uint p_firstVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	const uint		 vertex = p_firstVertex + p_vertexId;
	const DrawRecord draw	= loadDrawRecord( p_drawId );
	const uint		 atom	= indices[ vertex / VERTICES_PER_PATCH ];
	const float4	 data	= sesAtoms[ atom ];

	VertexOutput output;
	output.viewAtom = float4( mul( loadModel( draw.idModel ).matrixModelView, float4( data.xyz, 1.f ) ).xyz, data.w );
	output.elements = convexPatchElements[ atom ];
	output.model	= draw.idModel;
	output.color	= sesAtomColor( atom );
	output.selected = sesAtomSelection( atom );

	output.viewImpostorPosition = impostorPosition( output.viewAtom.xyz, output.viewAtom.w, vertex );
	output.position				= mul( camera.matrixProjection, float4( output.viewImpostorPosition, 1.f ) );
	return output;
}

bool isInPatch( const VertexOutput p_input, const float3 p_hit )
{
	const float3 direction = ( p_hit - p_input.viewAtom.xyz ) / p_input.viewAtom.w;
	const float3 centerToPoint
		= mul( loadModel( p_input.model ).matrixModelViewInv, float4( direction, 0.f ) ).xyz;

	for ( uint i = p_input.elements.x; i < p_input.elements.y; ++i )
	{
		const float4 sector = sesSectors[ i ];
		if ( acos( dot( centerToPoint, sector.xyz ) ) < sector.w )
		{
			return false;
		}
	}

	return true;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	const float3 origin	   = p_input.viewImpostorPosition;
	const float3 direction = rayDirection( origin );

	const float2 distances = intersectSphere( origin, direction, p_input.viewAtom );

	float3 hit	  = origin + direction * distances.x;
	bool   inside = false;
	if ( distances.x >= 0.f )
	{
		inside = isInPatch( p_input, hit );
		if ( !inside )
		{
			hit	   = origin + direction * distances.y;
			inside = isInPatch( p_input, hit );
		}
	}

	if ( !inside )
	{
#ifdef SHOW_IMPOSTORS
		return impostorOutput( p_input.viewImpostorPosition, p_input.selected );
#else
		discard;
#endif
	}

	float3 normal = normalize( p_input.viewAtom.xyz - hit );
	normal		  = dot( normal, direction ) < 0.f ? normal : -normal;
	return patchOutput( hit, normal, p_input.color, p_input.selected );
}
