module common;

import atom_attribute;
import camera;
import color_layout;
import impostor;
import packed_data;
import vertex_attribute;

public static const uint VERTICES_PER_PATCH = 6u;

static const float2 QUAD_CORNERS[ VERTICES_PER_PATCH ] = { float2( -1.f, -1.f ), float2( 1.f, -1.f ),
														   float2( -1.f, 1.f ),	 float2( -1.f, 1.f ),
														   float2( 1.f, -1.f ),	 float2( 1.f, 1.f ) };

static const float TWO_PI  = 6.2831853f;
static const float EPSILON = 1e-6f;

public StructuredBuffer<uint>	indices;
public StructuredBuffer<float4> sesAtoms;
public StructuredBuffer<uint>	sesAtomIds;

public struct FragmentOutput
{
	public uint4  packedData : SV_Target0;
	public float4 color : SV_Target1;
	public uint2  id : SV_Target2;
	public float  depth : SV_DepthGreaterEqual;
};

public FragmentOutput patchOutput(
	const float3 p_position,
	const float3 p_normal,
	const float3 p_color,
	const uint	 p_selected
)
{
	FragmentOutput output;
	output.packedData = packData( p_position, p_normal, p_selected );
	output.color	  = float4( p_color, 1.f );
	output.id		  = uint2( 0u );
	output.depth	  = computeDepth( p_position );
	return output;
}

public FragmentOutput impostorOutput( const float3 p_viewImpostorPosition, const uint p_selected )
{
	const float3 color = camera.isPerspective == 1u ? float3( 1.f, 0.f, 0.f ) : float3( 1.f, 0.f, 1.f );
	return patchOutput( p_viewImpostorPosition, -normalize( p_viewImpostorPosition ), color, p_selected );
}

public float3 sesAtomColor( const uint p_sesAtom )
{
	return colorLayout[ loadUInt16( atomColors, sesAtomIds[ p_sesAtom ] ) ].rgb;
}

public uint sesAtomSelection( const uint p_sesAtom )
{
	return loadUInt8( atomFlags, sesAtomIds[ p_sesAtom ] ) & ( 1u << FLAG_SELECTION );
}

public float3 impostorPosition( const float3 p_center, const float p_radius, const uint p_vertex )
{
	const float2 corner = QUAD_CORNERS[ p_vertex % VERTICES_PER_PATCH ];
	if ( camera.isPerspective == 1u )
	{
		const float	 distance = length( p_center );
		const float3 view	  = p_center / distance;
		const float3 center	  = p_center - p_radius * view;
		const float	 size	  = tan( asin( p_radius / distance ) ) * length( center );
		const float3 u		  = normalize( float3( 0.f, view.z, -view.y ) );
		const float3 v		  = cross( u, view );
		return center + ( corner.x * u + corner.y * v ) * size;
	}

	return p_center + float3( -corner * p_radius, p_radius );
}

public float3 rayDirection( const float3 p_viewImpostorPosition )
{
	return camera.isPerspective == 1u ? normalize( p_viewImpostorPosition ) : float3( 0.f, 0.f, -1.f );
}

public float3 faceCamera( const float3 p_normal, const float3 p_viewImpostorPosition )
{
	const float3 view = camera.isPerspective == 1u ? p_viewImpostorPosition : float3( 0.f, 0.f, -1.f );
	return faceforward( p_normal, view, p_normal );
}

public float length2( const float3 p_vector ) { return dot( p_vector, p_vector ); }

public float3 quatMult( const float4 p_quaternion, const float3 p_vector )
{
	const float3 axis = p_quaternion.xyz;
	return 2.f * dot( axis, p_vector ) * axis + ( p_quaternion.w * p_quaternion.w - dot( axis, axis ) ) * p_vector
		   + 2.f * p_quaternion.w * cross( axis, p_vector );
}

public float4 toLocalSpaceTransform( const float3 p_normal )
{
	const float3 front = float3( 0.f, 0.f, 1.f );
	if ( dot( p_normal, front ) < -1.f + 1e-4f )
	{
		return float4( 1.f, 0.f, 0.f, 0.f );
	}

	return normalize( float4( cross( p_normal, front ), 1.f + dot( p_normal, front ) ) );
}

public float3 orthogonalVector( const float3 p_normal )
{
	float3 reference = float3( 1.f, 0.f, 0.f );
	if ( abs( dot( p_normal, reference ) ) < 1e-4f )
	{
		reference = float3( 0.f, 1.f, 0.f );
	}
	return normalize( cross( p_normal, reference ) );
}

public float4 computeCircle( float4 p_atom1, float4 p_atom2, const float p_probeRadius )
{
	p_atom1.w += p_probeRadius;
	p_atom2.w += p_probeRadius;
	const float	 d		= length2( p_atom1.xyz - p_atom2.xyz );
	const float	 t		= ( p_atom1.w * p_atom1.w - p_atom2.w * p_atom2.w + d ) / ( 2.f * d );
	const float3 center = p_atom1.xyz + ( p_atom2.xyz - p_atom1.xyz ) * t;
	return float4( center, sqrt( p_atom1.w * p_atom1.w - length2( p_atom1.xyz - center ) ) );
}

public float4 computeSmallCircle( const float4 p_atom, const float3 p_normal, const float3 p_point )
{
	const float3 center = p_atom.xyz + p_normal * dot( p_normal, normalize( p_point - p_atom.xyz ) * p_atom.w );
	return float4( center, sqrt( p_atom.w * p_atom.w - length2( p_atom.xyz - center ) ) );
}

public float4 computeBoundingSphere( const float4 p_atom1, const float4 p_atom2, const float3 p_point )
{
	const float3 x		= normalize( p_point - p_atom1.xyz ) * p_atom1.w;
	const float	 ratio	= length( p_point - p_atom1.xyz )
						 / ( length( p_point - p_atom2.xyz ) + length( p_point - p_atom1.xyz ) );
	const float3 center = ratio * ( p_atom2.xyz - p_atom1.xyz );
	return float4( center + p_atom1.xyz, length( x - center ) );
}

public float angleBetweenEdges( const float3 p_u, const float3 p_v, const float3 p_normal )
{
	const float theta = acos( clamp( dot( p_u, p_v ) / ( length( p_u ) * length( p_v ) ), -1.f, 1.f ) );
	return determinant( float3x3( p_u, p_v, p_normal ) ) > 0.f ? theta : TWO_PI - theta;
}

public float3 closestPointOnCircle( const float4 p_circle, const float3 p_normal, const float3 p_point )
{
	const float3 centerToPoint = p_point + dot( p_circle.xyz - p_point, p_normal ) * p_normal - p_circle.xyz;
	const float	 distance	   = length( centerToPoint );
	if ( distance > EPSILON )
	{
		return p_circle.xyz + p_circle.w * centerToPoint / distance;
	}

	return p_circle.xyz + p_circle.w * orthogonalVector( p_normal );
}

public float2 intersectSphere( const float3 p_origin, const float3 p_direction, const float4 p_sphere )
{
	const float3 oc = p_origin - p_sphere.xyz;
	const float	 b	= dot( oc, p_direction );
	const float	 c	= dot( oc, oc ) - p_sphere.w * p_sphere.w;
	const float	 h	= b * b - c;
	if ( h < 0.f )
	{
		return float2( -1.f );
	}
	return float2( -b - sqrt( h ), -b + sqrt( h ) );
}

float2 intersectBox( const float3 p_origin, const float3 p_direction, const float3 p_radius )
{
	const float3 m	= 1.f / p_direction;
	const float3 n	= m * p_origin;
	const float3 k	= abs( m ) * p_radius;
	const float3 t1 = -n - k;
	const float3 t2 = -n + k;

	const float tNear = max( max( t1.x, t1.y ), t1.z );
	const float tFar  = min( min( t2.x, t2.y ), t2.z );
	if ( tNear > tFar || tFar < 0.f )
	{
		return float2( -1.f );
	}
	return float2( tNear, tFar );
}

public float2 intersectOrientedBox(
	const float3 p_origin,
	const float3 p_direction,
	const float3 p_position,
	const float3 p_dimension,
	const float4 p_rotation
)
{
	return intersectBox(
		quatMult( p_rotation, p_origin - p_position ), quatMult( p_rotation, p_direction ), p_dimension
	);
}
