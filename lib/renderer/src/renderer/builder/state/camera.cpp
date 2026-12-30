#include "renderer/builder/state/camera.hpp"
#include "renderer/binary_buffer.hpp"

namespace VTX::Renderer::Builder::State
{
	void Camera::upload( Context::ContextWrapper & p_context, const CameraAttribute::Data & p_data )
	{
		BinaryBuffer140 buffer;

		buffer.write( p_data.matrixView );
		buffer.write( p_data.matrixProjection );
		buffer.write( p_data.matrixViewInverse );
		buffer.write( p_data.matrixViewInverseTranspose );
		buffer.write( p_data.position );
		buffer.write( p_data.clipInfos );
		buffer.write( p_data.resolution );
		buffer.write( Vec2i() );
		buffer.write( static_cast<uint32_t>( p_data.isPerspective ) );
		buffer.write( p_data.tanHalfFov );
		buffer.close();

		p_context.setBuffer( Desc::Key { "Camera" }, buffer.bytes() );
	}
} // namespace VTX::Renderer::Builder::State
