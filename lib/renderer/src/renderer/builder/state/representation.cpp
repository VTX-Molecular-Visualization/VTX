#include "renderer/builder/state/representation.hpp"
#include "renderer/binary_buffer.hpp"
#include "renderer/geometry/ses.hpp"

namespace VTX::Renderer::Builder::State
{
	void Representation::upload(
		Context::ContextWrapper &					   p_context,
		std::span<const RepresentationAttribute::Data> p_representations
	)
	{
		BinaryBuffer<E_LAYOUT_TYPE::Std140> buffer;
		for ( const RepresentationAttribute::Data & representation : p_representations )
		{
			buffer.write( representation.sphereRadiusFixed );
			buffer.write( representation.radiusSphereAdd );
			buffer.write( static_cast<uint32_t>( representation.isSphereRadiusFixed ) );
			buffer.write( representation.radiusCylinder );
			buffer.write( static_cast<uint32_t>( representation.cylinderColorBlending ) );
			buffer.write( static_cast<uint32_t>( representation.ribbonColorBlending ) );
			buffer.write( representation.sesProbeRadius );
			buffer.write( Geometry::SES::MAX_PROBE_NEIGHBOR_NB );
			buffer.write( representation.sphereOpacity );
			buffer.write( representation.cylinderOpacity );
			buffer.write( representation.ribbonOpacity );
			buffer.write( representation.sesOpacity );
		}

		buffer.close();
		p_context.setBuffer( Desc::Key { "Representations" }, buffer.bytes() );
	}
} // namespace VTX::Renderer::Builder::State
