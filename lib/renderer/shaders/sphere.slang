import atom_attribute;
import camera;
import chemdb.atom;
import color_layout;
import draw_record;
import impostor;
import model;
import packed_data;
import representation;
import transparency;

//#define SHOW_IMPOSTORS

static const uint	VERTICES_PER_SPHERE					= 6u;
static const float2 QUAD_CORNERS[ VERTICES_PER_SPHERE ] = { float2( -1.f, -1.f ), float2( 1.f, -1.f ),
															float2( -1.f, 1.f ),  float2( -1.f, 1.f ),
															float2( 1.f, -1.f ),  float2( 1.f, 1.f ) };

StructuredBuffer<uint> indices;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewImpostorPosition;
	nointerpolation float3	viewSpherePosition;
	nointerpolation float	radius;
	nointerpolation float4	color;
	nointerpolation uint	id;
	nointerpolation uint	selected;
	nointerpolation float	opacity;
};

struct FragmentOutput
{
	uint4  packedData : SV_Target0;
	float4 color : SV_Target1;
	uint2  id : SV_Target2;
	float  depth : SV_DepthGreaterEqual;
};

VertexOutput primitiveVertex(
	const uint p_vertexId,
	const uint p_firstVertex,
	const uint p_drawId,
	const bool p_transparentPass
)
{
	const uint			 vertex			= p_firstVertex + p_vertexId;
	const DrawRecord	 draw			= loadDrawRecord( p_drawId );
	const Atom			 atom			= loadAtom( indices[ vertex / VERTICES_PER_SPHERE ] + draw.vertexOffset );
	const Representation representation = representations[ atom.representation ];

	VertexOutput output;
	output.viewSpherePosition = mul( loadModel( draw.idModel ).matrixModelView, float4( atom.position, 1.f ) ).xyz;
	output.radius			  = representation.isRadiusSphereFixed != 0u
									? representation.radiusSphereFixed
									: getVdwRadius( atom.symbol ) + representation.radiusSphereAdd;
	output.color			  = colorLayout[ atom.color ];
	output.id				  = atom.id;
	output.selected			  = isSelected( atom );
	output.opacity			  = representation.sphereOpacity;

	const float2 corner = QUAD_CORNERS[ vertex % VERTICES_PER_SPHERE ];
	if ( camera.isPerspective == 1u )
	{
		const float	 distance			= length( output.viewSpherePosition );
		const float3 view				= output.viewSpherePosition / distance;
		const float3 viewImpostorCenter = output.viewSpherePosition - output.radius * view;
		const float	 impostorSize		= tan( asin( output.radius / distance ) ) * length( viewImpostorCenter );
		const float3 u					= normalize( float3( 0.f, view.z, -view.y ) );
		const float3 v					= cross( u, view );

		output.viewImpostorPosition = viewImpostorCenter + ( corner.x * u + corner.y * v ) * impostorSize;
	}
	else
	{
		output.viewImpostorPosition = output.viewSpherePosition + float3( -corner * output.radius, output.radius );
	}

	output.position = mul( camera.matrixProjection, float4( output.viewImpostorPosition, 1.f ) );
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

FragmentOutput shade( const VertexOutput p_input, const float3 p_hit )
{
	FragmentOutput output;
	output.packedData = packData( p_hit, ( p_hit - p_input.viewSpherePosition ) / p_input.radius, p_input.selected );
	output.color	  = p_input.color;
	output.id		  = uint2( p_input.id, 0u );
	output.depth	  = computeDepth( p_hit );
	return output;
}

bool intersectSphere( const VertexOutput p_input, out float3 p_hit )
{
	const float3 impostor = p_input.viewImpostorPosition;
	const float3 sphere	  = p_input.viewSpherePosition;
	const float	 radius2  = p_input.radius * p_input.radius;

	float delta;
	if ( camera.isPerspective == 1u )
	{
		const float a = dot( impostor, impostor );
		const float b = dot( impostor, sphere );

		delta = b * b - a * ( dot( sphere, sphere ) - radius2 );
		p_hit = impostor * ( ( b - sqrt( delta ) ) / a );
	}
	else
	{
		const float2 offset = impostor.xy - sphere.xy;

		delta = radius2 - dot( offset, offset );
		p_hit = float3( impostor.xy, sphere.z + sqrt( delta ) );
	}

	return delta >= 0.f;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	float3 hit;
	if ( !intersectSphere( p_input, hit ) )
	{
#ifdef SHOW_IMPOSTORS
		return impostorOutput( p_input.viewImpostorPosition, -p_input.viewSpherePosition, p_input.selected );
#else
		discard;
#endif
	}

	return shade( p_input, hit );
}

[shader( "fragment" )]
TransparentOutput fragmentTransparent( const VertexOutput p_input )
{
	float3 hit;
	if ( !intersectSphere( p_input, hit ) || isBehindOpaque( hit, p_input.position.xy ) )
	{
		discard;
	}

	const float3 normal = ( hit - p_input.viewSpherePosition ) / p_input.radius;
	return transparentOutput( hit, normal, p_input.color.rgb, p_input.opacity, p_input.position.xy );
}

[shader( "fragment" )]
FrontOutput fragmentFront( const VertexOutput p_input )
{
	float3 hit;
	if ( !intersectSphere( p_input, hit ) || isBehindOpaque( hit, p_input.position.xy ) )
	{
		discard;
	}

	return frontOutput( hit );
}
