import shading.common;
import shading.surface;
import shading.toon_lighting;

[shader( "vertex" )]
ShadingVertex vertexMain( const uint p_vertexId : SV_VertexID ) { return shadingVertex( p_vertexId ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0
{ return shade<BasicSurface<ToonLighting>>( p_input ); }
