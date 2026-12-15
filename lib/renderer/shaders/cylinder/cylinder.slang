import atom_attribute;
import camera;
import color_layout;
import draw_record;
import impostor;
import model;
import packed_data;
import representation;

//#define SHOW_IMPOSTORS

static const uint VERTICES_PER_BOND					= 6u;
static const uint QUAD_CORNERS[ VERTICES_PER_BOND ] = { 0u, 1u, 2u, 2u, 1u, 3u };
static const uint COLOR_BLENDING_GRADIENT			= 1u;
static const float ID_EXTREMITY_RATIO				= 0.15f;

StructuredBuffer<uint> indices;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewImpostorPosition;
	nointerpolation float3	viewPosition0;
	nointerpolation float3	viewPosition1;
	nointerpolation float4	color0;
	nointerpolation float4	color1;
	nointerpolation uint	id0;
	nointerpolation uint	id1;
	nointerpolation uint	selected;
	nointerpolation float	radius;
	nointerpolation uint	colorBlendingMode;
};

struct FragmentOutput
{
	uint4  packedData : SV_Target0;
	float4 color : SV_Target1;
	uint2  id : SV_Target2;
	float  depth : SV_Depth;
};

[shader( "vertex" )]
VertexOutput vertexMain(
	const uint p_vertexId : SV_VertexID,
	const uint p_firstVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	const uint			 vertex			 = p_firstVertex + p_vertexId;
	const uint			 bond			 = vertex / VERTICES_PER_BOND;
	const DrawRecord	 draw			 = loadDrawRecord( p_drawId );
	const Atom			 atom0			 = loadAtom( indices[ bond * 2u ] + draw.vertexOffset );
	const Atom			 atom1			 = loadAtom( indices[ bond * 2u + 1u ] + draw.vertexOffset );
	const float4x4		 matrixModelView = loadModel( draw.idModel ).matrixModelView;
	const Representation representation	 = representations[ atom0.representation ];

	VertexOutput output;
	output.viewPosition0	 = mul( matrixModelView, float4( atom0.position, 1.f ) ).xyz;
	output.viewPosition1	 = mul( matrixModelView, float4( atom1.position, 1.f ) ).xyz;
	output.color0			 = colorLayout[ atom0.color ];
	output.color1			 = colorLayout[ atom1.color ];
	output.id0				 = atom0.id;
	output.id1				 = atom1.id;
	output.selected			 = isSelected( atom0 ) & isSelected( atom1 );
	output.radius			 = representation.radiusCylinder;
	output.colorBlendingMode = representation.cylinderColorBlendingMode;

	const bool	 flip		   = output.viewPosition0.z < output.viewPosition1.z;
	const float3 viewImpostor0 = flip ? output.viewPosition1 : output.viewPosition0;
	const float3 viewImpostor1 = flip ? output.viewPosition0 : output.viewPosition1;

	const float3 view = camera.isPerspective == 1u
							? normalize( ( viewImpostor0 + viewImpostor1 ) * 0.5f )
							: normalize( float3( 0.f, 0.f, ( viewImpostor0.z + viewImpostor1.z ) * 0.5f ) );
	const float3 z	  = normalize( viewImpostor1 - viewImpostor0 );
	const float3 x	  = normalize( cross( view, z ) );
	const float3 y	  = cross( x, z );

	const float	 radius	   = output.radius;
	const float	 distance0 = length( viewImpostor0 );
	const float	 distance1 = length( viewImpostor1 );
	const float	 sinAngle  = radius / distance0;
	const float3 y1		   = y * radius;
	const float3 x2		   = x * radius * cos( asin( sinAngle ) );
	const float3 y2		   = y1 * sinAngle;
	const float3 x3		   = x * ( distance1 - radius ) * tan( asin( radius / distance1 ) );

	const uint	corner = QUAD_CORNERS[ vertex % VERTICES_PER_BOND ];
	const float side   = ( corner & 1u ) != 0u ? 1.f : -1.f;

	output.viewImpostorPosition = corner < 2u ? viewImpostor0 + side * x2 + y2 : viewImpostor1 + side * x3 + y1;
	output.position				= mul( camera.matrixProjection, float4( output.viewImpostorPosition, 1.f ) );
	return output;
}

#ifdef SHOW_IMPOSTORS
FragmentOutput impostorOutput( const float3 p_viewImpostorPosition, const float3 p_normal, const uint p_selected )
{
	FragmentOutput output;
	output.packedData = packData( p_viewImpostorPosition, p_normal, p_selected );
	output.color	  = camera.isPerspective == 1u ? float4( 1.f, 0.f, 0.f, 1.f ) : float4( 1.f, 0.f, 1.f, 1.f );
	output.id		  = uint2( 0u );
	output.depth	  = computeDepth( p_viewImpostorPosition );
	return output;
}
#endif

FragmentOutput shade( const VertexOutput p_input, const float3 p_origin, const float3 p_direction )
{
	const float3 v1v0 = p_input.viewPosition1 - p_input.viewPosition0;
	const float3 v0	  = p_origin - p_input.viewPosition0;

	const float d0 = dot( v1v0, v1v0 );
	const float d1 = dot( v1v0, p_direction );
	const float d2 = dot( v1v0, v0 );

	const float a = d0 - d1 * d1;
	const float b = d0 * dot( v0, p_direction ) - d2 * d1;
	const float c = d0 * dot( v0, v0 ) - d2 * d2 - p_input.radius * p_input.radius * d0;
	const float h = b * b - a * c;

	if ( h < 0.f )
	{
#ifdef SHOW_IMPOSTORS
		return impostorOutput( p_input.viewImpostorPosition, -p_direction, p_input.selected );
#else
		discard;
#endif
	}

	const float t = ( -b - sqrt( h ) ) / a;
	const float y = d2 + t * d1;

	if ( y < 0.f || y > d0 )
	{
#ifdef SHOW_IMPOSTORS
		return impostorOutput( p_input.viewImpostorPosition, -p_direction, p_input.selected );
#else
		discard;
#endif
	}

	const float	 ratio	= y / d0;
	const float3 hit	= p_origin + p_direction * t;
	const float3 normal = ( hit - p_input.viewPosition0 - v1v0 * ratio ) / p_input.radius;

	FragmentOutput output;
	output.packedData = packData( hit, normal, p_input.selected );
	output.color	  = p_input.colorBlendingMode == COLOR_BLENDING_GRADIENT
							? lerp( p_input.color0, p_input.color1, ratio )
							: ( ratio > 0.5f ? p_input.color1 : p_input.color0 );
	output.id		  = ratio < ID_EXTREMITY_RATIO			? uint2( p_input.id0, 0u )
					  : ratio > 1.f - ID_EXTREMITY_RATIO ? uint2( p_input.id1, 0u )
														: uint2( p_input.id0, p_input.id1 );
	output.depth	  = computeDepth( hit );
	return output;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	if ( camera.isPerspective == 1u )
	{
		return shade( p_input, float3( 0.f ), normalize( p_input.viewImpostorPosition ) );
	}

	return shade( p_input, p_input.viewImpostorPosition, float3( 0.f, 0.f, -1.f ) );
}
