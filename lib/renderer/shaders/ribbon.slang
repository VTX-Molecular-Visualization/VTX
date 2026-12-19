// Implementation of:
// Instant visualization of secondary structures of molecular models
// P. Hermosilla & V. Guallar & A. Vinacua & P.P. Vázquez
// Eurographics Workshop on Visual Computing for Biology and Medicine (2015)

import camera;
import color_layout;
import draw_record;
import model;
import packed_data;
import representation;
import residue_attribute;
import transparency;

static const uint CONTROL_POINTS_PER_SEGMENT		= 4u;
static const uint SUBDIVISIONS						= 8u;
static const uint VERTICES_PER_QUAD					= 6u;
static const uint VERTICES_PER_SEGMENT				= SUBDIVISIONS * VERTICES_PER_QUAD;
static const uint QUAD_CORNERS[ VERTICES_PER_QUAD ]	= { 0u, 1u, 2u, 2u, 1u, 3u };
static const uint SECONDARY_STRUCTURE_STRAND		= 6u;
static const uint COLOR_BLENDING_GRADIENT			= 1u;
static const float RADIUS							= 0.4f;
static const float ARROW_OFFSET						= 3.f;
static const float DIRECTION_FACTORS[ 9 ]			= { 2.f, 2.f, 2.f, 2.f, 2.f, 2.f, 3.f, 0.5f, 0.5f };

StructuredBuffer<uint> indices;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewPosition;
	float3					normal;
	float4					color;
	nointerpolation uint	selected;
	nointerpolation uint	id;
	nointerpolation float	opacity;
};

struct FragmentOutput
{
	uint4  packedData : SV_Target0;
	float4 color : SV_Target1;
	uint2  id : SV_Target2;
};

float3 controlPointNormal( const Residue p_previous, const Residue p_current, const Residue p_next )
{
	const float3 direction = p_current.direction * ( p_next.position.w - p_current.position.w );
	const float3 chord	   = normalize( p_next.position.xyz - p_previous.position.xyz );
	return normalize( cross( chord, direction ) );
}

VertexOutput primitiveVertex(
	const uint p_vertexId,
	const uint p_firstVertex,
	const uint p_drawId,
	const bool p_transparentPass
)
{
	const uint		 vertex	 = p_firstVertex + p_vertexId;
	const uint		 segment = vertex / VERTICES_PER_SEGMENT;
	const uint		 local	 = vertex % VERTICES_PER_SEGMENT;
	const uint		 corner	 = QUAD_CORNERS[ local % VERTICES_PER_QUAD ];
	const DrawRecord draw	 = loadDrawRecord( p_drawId );

	Residue residues[ CONTROL_POINTS_PER_SEGMENT ];
	for ( uint i = 0u; i < CONTROL_POINTS_PER_SEGMENT; ++i )
	{
		residues[ i ] = loadResidue( indices[ segment * CONTROL_POINTS_PER_SEGMENT + i ] + draw.vertexOffset );
	}

	const float u	 = float( local / VERTICES_PER_QUAD + ( corner >> 1u ) ) / float( SUBDIVISIONS );
	const float side = ( corner & 1u ) != 0u ? 1.f : -1.f;

	const float3 p01 = lerp( residues[ 0 ].position.xyz, residues[ 1 ].position.xyz, ( u + 2.f ) / 3.f );
	const float3 p12 = lerp( residues[ 1 ].position.xyz, residues[ 2 ].position.xyz, ( u + 1.f ) / 3.f );
	const float3 p23 = lerp( residues[ 2 ].position.xyz, residues[ 3 ].position.xyz, u / 3.f );
	const float3 p02 = lerp( p01, p12, ( u + 1.f ) / 2.f );
	const float3 p13 = lerp( p12, p23, u / 2.f );

	const float3 tangent  = normalize( p13 - p02 );
	const float3 normal1  = controlPointNormal( residues[ 0 ], residues[ 1 ], residues[ 2 ] );
	const float3 normal2  = controlPointNormal( residues[ 1 ], residues[ 2 ], residues[ 3 ] );
	const float3 normal	  = normalize( lerp( normal1, normal2, u ) );
	const float3 binormal = cross( normal, tangent );

	const float directionFactor
		= lerp( DIRECTION_FACTORS[ residues[ 1 ].type ], DIRECTION_FACTORS[ residues[ 2 ].type ], u );
	const bool	strandEnd = residues[ 1 ].type == SECONDARY_STRUCTURE_STRAND
						   && residues[ 2 ].type != SECONDARY_STRUCTURE_STRAND;
	const float width	  = directionFactor + ( strandEnd ? lerp( ARROW_OFFSET, 0.f, u ) : 0.f );

	const float3 position
		= lerp( p02, p13, u ) + ( binormal * width + normal * ( width / directionFactor ) ) * RADIUS * side;

	const Model			 model			= loadModel( draw.idModel );
	const Representation representation = representations[ residues[ 1 ].representation ];
	const float4		 color1			= colorLayout[ residues[ 1 ].color ];

	VertexOutput output;
	output.viewPosition = mul( model.matrixModelView, float4( position, 1.f ) ).xyz;
	output.normal		= mul( model.matrixNormal, float4( normal, 0.f ) ).xyz;
	output.color		= representation.ribbonColorBlendingMode == COLOR_BLENDING_GRADIENT
							  ? lerp( color1, colorLayout[ residues[ 2 ].color ], u )
							  : color1;
	output.selected		= isSelected( residues[ 1 ] );
	output.id			= residues[ 1 ].id;
	output.opacity		= representation.ribbonOpacity;
	output.position		= mul( camera.matrixProjection, float4( output.viewPosition, 1.f ) );
	if ( !isInPass( output.opacity, p_transparentPass ) )
	{
		output.position = CULLED_POSITION;
	}
	return output;
}

[shader( "vertex" )]
VertexOutput vertexMain(
	const uint p_vertexId : SV_VertexID,
	const uint p_firstVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	return primitiveVertex( p_vertexId, p_firstVertex, p_drawId, false );
}

[shader( "vertex" )]
VertexOutput vertexTransparent(
	const uint p_vertexId : SV_VertexID,
	const uint p_firstVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	return primitiveVertex( p_vertexId, p_firstVertex, p_drawId, true );
}

float3 ribbonNormal( const VertexOutput p_input )
{
	float3 normal = normalize( p_input.normal );
	if ( dot( normal, p_input.viewPosition ) > 0.f )
	{
		normal = -normal;
	}
	return normal;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	const float3 normal = ribbonNormal( p_input );

	FragmentOutput output;
	output.packedData = packData( p_input.viewPosition, normal, p_input.selected );
	output.color	  = p_input.color;
	output.id		  = uint2( p_input.id, 0u );
	return output;
}

[shader( "fragment" )]
TransparentOutput fragmentTransparent( const VertexOutput p_input )
{
	if ( isBehindOpaque( p_input.viewPosition, p_input.position.xy ) )
	{
		discard;
	}

	return transparentOutput(
		p_input.viewPosition, ribbonNormal( p_input ), p_input.color.rgb, p_input.opacity, p_input.position.xy
	);
}

[shader( "fragment" )]
FrontOutput fragmentFront( const VertexOutput p_input )
{
	if ( isBehindOpaque( p_input.viewPosition, p_input.position.xy ) )
	{
		discard;
	}

	return frontOutput( p_input.viewPosition );
}
