import shading.common;
import shading.flat_lighting;
import shading.surface;

[shader( "vertex" )]
ShadingVertex vertexMain( const uint p_vertexId : SV_VertexID ) { return shadingVertex( p_vertexId ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0
{ return shade<BasicSurface<FlatLighting>>( p_input ); }
