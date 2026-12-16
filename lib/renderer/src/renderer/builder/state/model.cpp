#include "renderer/builder/state/model.hpp"
#include "renderer/binary_buffer.hpp"

namespace VTX::Renderer::Builder::State
{
	void Model::upload( Context::ContextWrapper & p_context, std::span<const ModelAttribute::Data> p_models )
	{
		if ( p_models.empty() )
		{
			return;
		}

		BinaryBuffer430 buffer;
		for ( const ModelAttribute::Data & model : p_models )
		{
			buffer.write( model.matrixModelView );
			buffer.write( model.matrixModelViewInverse );
			buffer.write( model.matrixNormal );
		}

		buffer.close();

		p_context.setBuffer( Desc::Key { "Models" }, buffer.bytes() );
	}
} // namespace VTX::Renderer::Builder::State
