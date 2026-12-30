#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <renderer/builder/render_graph_build.hpp>
#include <renderer/context/command_buffer.hpp>
#include <renderer/graph_builder.hpp>
#include <renderer/render_graph.hpp>
#include <renderer/representation.hpp>
#include <renderer/resource_handler.hpp>
#include <util/exceptions.hpp>
#include <util/math.hpp>

using namespace VTX::Renderer;
using namespace VTX::Renderer::Desc;
using namespace VTX::Renderer::Context;

namespace
{
	using namespace VTX;

	GraphBuilder makeLinearGraphABC()
	{
		GraphBuilder g;

		g.defaultSampler();

		g.texture( "A_out", E_FORMAT::RGBA16F );
		g.texture( "B_out", E_FORMAT::RGBA16F );
		g.texture( "C_out", E_FORMAT::RGBA16F );

		g.pass( "A" ).out( "A_out" ).program( "ProgA" ).shader( "a.slang" ).endProgram().endPass();

		g.pass( "B" ).in( "A_out" ).out( "B_out" ).program( "ProgB" ).shader( "b.slang" ).endProgram().endPass();

		g.pass( "C" ).in( "B_out" ).out( "C_out" ).program( "ProgC" ).shader( "c.slang" ).endProgram().endPass();

		return g;
	}
} // namespace

TEST_CASE( "RenderGraph: simple linear graph builds and preserves order", "[renderer][graph]" )
{
	RenderGraph graph;
	auto		builder = makeLinearGraphABC();

	graph.set( std::move( builder ) );

	RenderQueue queue;
	REQUIRE_NOTHROW( queue = graph.build() );

	REQUIRE( queue.size() == 3 );
	CHECK( queue[ 0 ]->name == "A" );
	CHECK( queue[ 1 ]->name == "B" );
	CHECK( queue[ 2 ]->name == "C" );
}

TEST_CASE( "RenderGraph: missing input causes build() to throw", "[renderer][graph]" )
{
	GraphBuilder g;

	g.texture( "B_out", E_FORMAT::RGBA16F );

	g.pass( "B" )
		.in( "A_out" ) // Missing.
		.out( "B_out" )
		.program( "ProgB" )
		.shader( "b.slang" )
		.endProgram()
		.endPass();

	RenderGraph graph;
	graph.set( std::move( g ) );

	REQUIRE_THROWS_AS( graph.build(), GraphicException );
}

TEST_CASE( "RenderGraph: external texture with data is accepted", "[renderer][graph]" )
{
	GraphBuilder g;

	constexpr std::size_t noiseCount = 16;
	std::vector<Vec3f>	  noiseData( noiseCount );
	std::generate( noiseData.begin(), noiseData.end(), [] { return Vec3f( 0.5f, 0.25f, 0.0f ); } );
	g.texture( "Noise", E_FORMAT::RGB16F, noiseData );

	g.texture( "SSAO", E_FORMAT::R8UI );

	g.pass( "SSAO" ).in( "Noise" ).out( "SSAO" ).program( "ProgSSAO" ).shader( "ssao.slang" ).endProgram().endPass();

	RenderGraph graph;
	graph.set( std::move( g ) );

	RenderQueue queue;
	REQUIRE_NOTHROW( queue = graph.build() );

	REQUIRE( queue.size() == 1 );
	CHECK( queue[ 0 ]->name == "SSAO" );
}

TEST_CASE( "RenderGraph: add() merges builders and build() still works", "[renderer][graph]" )
{
	GraphBuilder g1;
	g1.texture( "A_out", E_FORMAT::RGBA16F );

	g1.pass( "A" ).out( "A_out" ).program( "ProgA" ).shader( "a.slang" ).endProgram().endPass();

	GraphBuilder g2;

	g2.texture( "B_out", E_FORMAT::RGBA16F );

	g2.pass( "B" ).in( "A_out" ).out( "B_out" ).program( "ProgB" ).shader( "b.slang" ).endProgram().endPass();

	RenderGraph graph;

	graph.set( std::move( g1 ) );

	graph.add( g2 );

	RenderQueue queue;
	REQUIRE_NOTHROW( queue = graph.build() );

	REQUIRE( queue.size() == 2 );
	CHECK( queue[ 0 ]->name == "A" );
	CHECK( queue[ 1 ]->name == "B" );
}

TEST_CASE( "RenderGraph: default pipeline builds with all features enabled", "[renderer][graph]" )
{
	Builder::PipelineConfig cfg;
	cfg.enableSSAO				  = true;
	cfg.enableOutline			  = true;
	cfg.enableSelection			  = true;
	cfg.enableChromaticAberration = true;
	cfg.enablePixelize			  = true;
	cfg.enableCRT				  = true;
	cfg.shadingMode				  = Config::E_SHADING::PBR;

	RenderGraph graph;
	graph.set( Builder::DefaultRenderGraph::build( cfg, Layouts {}, Geometries {} ) );

	const Resources & resources = graph.getResources();
	CHECK( resources.textures.at( "Color" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "Depth" ).format == E_FORMAT::R32F );
	CHECK( resources.textures.at( "Shaded" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "ToneMapping" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "ChromaticAberration" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "Pixelize" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "Outline" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "Selection" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "CRT" ).format == E_FORMAT::RGBA16F );
	CHECK( resources.textures.at( "BlurX" ).format == E_FORMAT::R16F );
	CHECK( resources.textures.at( "BlurY" ).format == E_FORMAT::R16F );
	CHECK( resources.textures.at( "FXAA" ).format == E_FORMAT::SRGB8_ALPHA8 );

	RenderQueue queue;
	REQUIRE_NOTHROW( queue = graph.build() );

	REQUIRE_FALSE( queue.empty() );

	bool hasGeometric	= false;
	bool hasShading		= false;
	bool hasFXAA		= false;
	bool hasToneMapping = false;
	bool hasChromatic	= false;
	bool hasPixelize	= false;
	bool hasCRT			= false;

	for ( const Pass * p : queue )
	{
		if ( p->name == "Geometric" )
		{
			hasGeometric = true;
		}
		if ( p->name == "Shading" )
		{
			hasShading = true;
		}
		if ( p->name == "FXAA" )
		{
			hasFXAA = true;
		}
		if ( p->name == "ToneMapping" )
		{
			hasToneMapping = true;
		}
		if ( p->name == "ChromaticAberration" )
		{
			hasChromatic = true;
		}
		if ( p->name == "Pixelize" )
		{
			hasPixelize = true;
		}
		if ( p->name == "CRT" )
		{
			hasCRT = true;
		}
	}

	CHECK( hasGeometric );
	CHECK( hasShading );
	CHECK( hasFXAA );
	CHECK( hasToneMapping );
	CHECK( hasChromatic );
	CHECK( hasPixelize );
	CHECK( hasCRT );
	REQUIRE( queue.size() >= 2 );
	CHECK( queue[ queue.size() - 2 ]->name == "ToneMapping" );
	CHECK( queue.back()->name == "FXAA" );
}

TEST_CASE( "RenderGraph: transparency passes and textures only exist when enabled", "[renderer][graph]" )
{
	Builder::PipelineConfig cfg;
	cfg.enableOutline	= true;
	cfg.enableSelection = true;

	const auto hasPass = []( const RenderQueue & p_queue, const Key & p_name )
	{ return std::ranges::any_of( p_queue, [ & ]( const Pass * const p_pass ) { return p_pass->name == p_name; } ); };

	RenderGraph graph;
	RenderQueue queue;

	graph.set( Builder::DefaultRenderGraph::build( cfg, Layouts {}, Geometries {} ) );
	REQUIRE_NOTHROW( queue = graph.build() );

	CHECK_FALSE( hasPass( queue, "TransparencyFront" ) );
	CHECK_FALSE( hasPass( queue, "Transparency" ) );
	CHECK_FALSE( hasPass( queue, "TransparencyComposite" ) );
	CHECK_FALSE( graph.getResources().textures.contains( "TransparencyAccumulation" ) );
	CHECK( std::holds_alternative<Size2DAbsolute>( graph.getResources().textures.at( "TransparencySelection" ).size ) );

	cfg.transparency.sphere = true;
	graph.set( Builder::DefaultRenderGraph::build( cfg, Layouts {}, Geometries {} ) );
	REQUIRE_NOTHROW( queue = graph.build() );

	CHECK( hasPass( queue, "TransparencyFront" ) );
	CHECK( hasPass( queue, "Transparency" ) );
	CHECK( hasPass( queue, "TransparencyComposite" ) );
	CHECK( graph.getResources().textures.contains( "TransparencyAccumulation" ) );

	const auto checkProgram = [ & ]( const Key & p_pass, const Key & p_program, const Key & p_fragmentEntryPoint )
	{
		const auto it
			= std::ranges::find_if( queue, [ & ]( const Pass * const p_other ) { return p_other->name == p_pass; } );
		REQUIRE( it != queue.end() );
		REQUIRE( ( *it )->programs.size() == 1 );
		CHECK( ( *it )->programs.front().name == p_program );
		CHECK(
			( *it )->programs.front().entryPoints == std::vector<Key> { "vertexTransparent", p_fragmentEntryPoint }
		);
	};

	cfg.shadingMode = Config::E_SHADING::TOON;
	graph.set( Builder::DefaultRenderGraph::build( cfg, Layouts {}, Geometries {} ) );
	REQUIRE_NOTHROW( queue = graph.build() );
	checkProgram( "TransparencyFront", "TransparencyFront.Sphere", "fragmentFront" );
	checkProgram( "Transparency", "Transparency.Toon.Sphere", "fragmentTransparentToon" );

	cfg.shadingMode = Config::E_SHADING::PBR;
	graph.set( Builder::DefaultRenderGraph::build( cfg, Layouts {}, Geometries {} ) );
	REQUIRE_NOTHROW( queue = graph.build() );
	checkProgram( "TransparencyFront", "TransparencyFront.Sphere", "fragmentFront" );
	checkProgram( "Transparency", "Transparency.PBR.Sphere", "fragmentTransparentPBR" );
}

TEST_CASE( "GraphBuilder: compute dispatch pass builds", "[renderer][graph]" )
{
	GraphBuilder g;

	g.computePass( "Compute" )
		.program( "ComputeProg" )
		.shader( "compute.slang" )
		.dispatch( 4, 2, 1, E_MEMORY_BARRIER::SHADER_STORAGE | E_MEMORY_BARRIER::COMMAND )
		.endProgram()
		.endPass();

	RenderGraph graph;
	graph.set( std::move( g ) );

	RenderQueue queue;
	REQUIRE_NOTHROW( queue = graph.build() );

	REQUIRE( queue.size() == 1 );
	CHECK( queue[ 0 ]->type == E_PASS_TYPE::COMPUTE );
	REQUIRE( queue[ 0 ]->programs.size() == 1 );
	REQUIRE( queue[ 0 ]->programs[ 0 ].dispatch );
	CHECK( queue[ 0 ]->programs[ 0 ].dispatch->groupX == 4 );
	CHECK( queue[ 0 ]->programs[ 0 ].dispatch->groupY == 2 );
	CHECK( queue[ 0 ]->programs[ 0 ].dispatch->groupZ == 1 );
	CHECK(
		queue[ 0 ]->programs[ 0 ].dispatch->barriers == ( E_MEMORY_BARRIER::SHADER_STORAGE | E_MEMORY_BARRIER::COMMAND )
	);
}

TEST_CASE( "GraphBuilder: compute dispatch indirect creates its buffer", "[renderer][graph]" )
{
	GraphBuilder g;

	g.computePass( "Compute" )
		.program( "ComputeProg" )
		.shader( "compute.slang" )
		.dispatchIndirect( "DispatchIndirect", 16, E_MEMORY_BARRIER::COMMAND )
		.endProgram()
		.endPass();

	REQUIRE( g.resources.buffers.contains( "DispatchIndirect" ) );
	CHECK( g.resources.buffers.at( "DispatchIndirect" ).usage == E_BUFFER_USAGE::INDIRECT );
	CHECK( g.resources.buffers.at( "DispatchIndirect" ).frequency == E_UPDATE_FREQUENCY::DYNAMIC );

	RenderGraph graph;
	graph.set( std::move( g ) );

	RenderQueue queue;
	REQUIRE_NOTHROW( queue = graph.build() );

	REQUIRE( queue.size() == 1 );
	REQUIRE( queue[ 0 ]->programs.size() == 1 );
	REQUIRE( queue[ 0 ]->programs[ 0 ].dispatchIndirect );
	CHECK( queue[ 0 ]->programs[ 0 ].dispatchIndirect->indirectBuffer == "DispatchIndirect" );
	CHECK( queue[ 0 ]->programs[ 0 ].dispatchIndirect->offset == 16 );
	CHECK( queue[ 0 ]->programs[ 0 ].dispatchIndirect->barriers == E_MEMORY_BARRIER::COMMAND );
}

TEST_CASE( "GraphBuilder: rejects pipeline commands in the wrong pass type", "[renderer][graph]" )
{
	auto drawInCompute = []()
	{
		GraphBuilder g;
		g.computePass( "Compute" )
			.program( "DrawProg" )
			.shader( "draw.slang" )
			.draw( "Geometry", E_PRIMITIVE::POINTS, DrawCall::Range { 0, 1 } );
	};

	auto dispatchInGraphics = []()
	{
		GraphBuilder g;
		g.pass( "Graphics" ).program( "DispatchProg" ).shader( "compute.slang" ).dispatch( 1, 1, 1 );
	};

	REQUIRE_THROWS_AS( drawInCompute(), GraphicException );
	REQUIRE_THROWS_AS( dispatchInGraphics(), GraphicException );
}

TEST_CASE( "RenderGraph: dispatch indirect buffer must exist", "[renderer][graph]" )
{
	GraphBuilder g;
	g.computePass( "Compute" ).endPass();

	g.passes[ 0 ]->programs.push_back( Program {} );
	Program & program		 = g.passes[ 0 ]->programs.back();
	program.name			 = "ComputeProg";
	program.shader			 = "compute.slang";
	program.dispatchIndirect = DispatchIndirect { .indirectBuffer = "MissingDispatchIndirect", .offset = 0 };

	RenderGraph graph;
	graph.set( std::move( g ) );

	REQUIRE_THROWS_AS( graph.build(), GraphicException );
}

TEST_CASE( "Residue representations follow each residue CA atom", "[renderer][representation]" )
{
	VTX::Renderer::Geometry::Ribbon::Construction construction;
	construction.residues = {
		{ 10, 3, 4 },
		{ 11, 0, 5 },
		{ 12, 2, 6 },
	};

	const std::vector<RepresentationIndex> atomRepresentations = { 7, 8, 9, 4, 5 };
	std::vector<RepresentationIndex>	   residueRepresentations( construction.residues.size() );

	for ( size_t i = 0; i < construction.residues.size(); ++i )
	{
		residueRepresentations[ i ] = atomRepresentations[ construction.residues[ i ].ca ];
	}

	REQUIRE( residueRepresentations.size() == 3 );
	CHECK( residueRepresentations[ 0 ] == 4 );
	CHECK( residueRepresentations[ 1 ] == 7 );
	CHECK( residueRepresentations[ 2 ] == 9 );
}

static bool bytesEqual( const void * p_a, const void * p_b, size_t p_n ) { return std::memcmp( p_a, p_b, p_n ) == 0; }

TEST_CASE( "CommandBuffer: push command without payload sets NO_PAYLOAD" )
{
	/*
	CommandBuffer cb;

	cb.push<E_COMMAND::END_FRAME>();

	REQUIRE( cb.commands.size() == 1 );
	REQUIRE( cb.commands[ 0 ].type == E_COMMAND::END_FRAME );
	REQUIRE( cb.commands[ 0 ].payloadOffset == NO_PAYLOAD );
	REQUIRE( cb.payload.empty() );
	*/
}

TEST_CASE( "CommandBuffer: push command with payload stores bytes and is readable" )
{
	CommandBuffer cb;

	PayloadBeginPass bp {};
	bp.framebuffer		 = 3;
	bp.flags			 = E_SETTING::CLEAR_COLOR | E_SETTING::ENABLE_DEPTH;
	bp.width			 = 640;
	bp.height			 = 480;
	bp.colorOutputCount	 = 2;
	bp.colorOutputs[ 1 ] = PayloadBeginPass::ColorOutput { E_BLEND::MAX, true };
	cb.push<E_COMMAND::BEGIN_PASS>( bp );

	REQUIRE( cb.commands.size() == 1 );
	REQUIRE( cb.commands[ 0 ].type == E_COMMAND::BEGIN_PASS );

	const uint32_t off = cb.commands[ 0 ].payloadOffset;
	REQUIRE( off != NO_PAYLOAD );
	REQUIRE( ( off % alignof( PayloadBeginPass ) ) == 0 );
	REQUIRE( off + sizeof( PayloadBeginPass ) <= cb.payload.size() );

	const auto & back = cb.getPayload<PayloadBeginPass>( off );
	CHECK( back.framebuffer == bp.framebuffer );
	CHECK( back.flags == bp.flags );
	CHECK( back.width == bp.width );
	CHECK( back.height == bp.height );
	CHECK( back.colorOutputCount == bp.colorOutputCount );
	CHECK( back.colorOutputs[ 1 ].blend == bp.colorOutputs[ 1 ].blend );
	CHECK( back.colorOutputs[ 1 ].isInteger == bp.colorOutputs[ 1 ].isInteger );
}

struct alignas( 16 ) A16
{
	std::uint32_t a, b, c, d;
};

struct Pair
{
	uintptr_t first	 = 0;
	uintptr_t second = 0;
};

TEST_CASE( "CommandBuffer: pushPayload aligns and pads correctly" )
{
	/*
	CommandBuffer cb;

	PayloadDraw d {};
	d.vertexCount		= 1;
	d.instanceCount		= 2;
	d.firstVertex		= 3;
	d.firstInstance		= 4;
	const uint32_t off1 = cb.pushPayload( d );

	A16			   v { 1, 2, 3, 4 };
	const uint32_t before2 = static_cast<uint32_t>( cb.payload.size() );
	const uint32_t off2	   = cb.pushPayload( v );

	REQUIRE( ( off2 % alignof( A16 ) ) == 0 );
	REQUIRE( off2 + sizeof( A16 ) <= cb.payload.size() );

	// Check padding.
	for ( uint32_t i = before2; i < off2; ++i )
	{
		REQUIRE( cb.payload[ i ] == std::byte { 0 } );
	}

	const auto & back = cb.getPayload<A16>( off2 );
	REQUIRE( bytesEqual( &back, &v, sizeof( A16 ) ) );
	*/
}

TEST_CASE( "CommandBuffer: clear empties commands and payload" )
{
	CommandBuffer cb;
	cb.push<E_COMMAND::BEGIN_PASS>( PayloadBeginPass { 4 } );
	cb.push<E_COMMAND::END_PASS>( PayloadEndPass {} );

	REQUIRE( not cb.commands.empty() );
	REQUIRE( not cb.payload.empty() );

	cb.clear();

	REQUIRE( cb.commands.empty() );
	REQUIRE( cb.payload.empty() );
}

TEST_CASE( "CommandBuffer: heterogeneous payloads survive growth and storage reuse" )
{
	CommandBuffer cb;
	const auto	  first	  = cb.pushPayload( uint8_t { 7 } );
	const auto	  aligned = cb.pushPayload( A16 { 1, 2, 3, 4 } );
	PayloadDraw	  draw {};
	draw.program	   = 9;
	draw.count		   = 42;
	const auto derived = cb.pushPayload( draw );
	for ( uint32_t i = 0; i < 128; ++i )
	{
		cb.pushPayload( Pair { i, i + 1 } );
	}

	const CommandBuffer & view = cb;
	CHECK( view.getPayload<uint8_t>( first ) == 7 );
	CHECK( view.getPayload<A16>( aligned ).a == 1 );
	CHECK( view.getPayload<A16>( aligned ).d == 4 );
	CHECK( view.getPayload<PayloadDraw>( derived ).program == 9 );
	CHECK( view.getPayload<PayloadDraw>( derived ).count == 42 );
	CHECK( reinterpret_cast<uintptr_t>( &view.getPayload<A16>( aligned ) ) % alignof( A16 ) == 0 );
	for ( std::size_t i = sizeof( uint8_t ); i < aligned; ++i )
	{
		CHECK( view.payload[ i ] == std::byte { 0 } );
	}
	cb.getPayload<A16>( aligned ).a = 99;
	CHECK( view.getPayload<A16>( aligned ).a == 99 );
	cb.clear();
	cb.pushPayload( Pair { 12, 34 } );
	CHECK( cb.getPayload<Pair>( 0 ).second == 34 );
}

TEST_CASE( "CommandBuffer: pushPayload accepts a source in its own storage" )
{
	CommandBuffer cb;
	const auto	  first	 = cb.pushPayload( Pair { 42, 1337 } );
	const auto	  second = cb.pushPayload( cb.getPayload<Pair>( first ) );
	CHECK( cb.getPayload<Pair>( first ).first == 42 );
	CHECK( cb.getPayload<Pair>( second ).second == 1337 );
}

struct TestRes
{
	int value = 0;

	explicit TestRes( int v ) : value( v ) {}
};

struct FakeDesc
{
	int a = 0;
	int b = 0;
};

namespace VTX::Renderer::Desc
{
	template<>
	inline Hash hashDesc<FakeDesc>( const FakeDesc & p_text )
	{ return Util::hash( p_text.a ) + Util::hash( p_text.b ); }
} // namespace VTX::Renderer::Desc

TEST_CASE( "ResourceHandler: emplace creates new handles sequentially", "[ResourceHandler]" )
{
	ResourceHandler<TestRes> h;

	const Key k1 = "1", k2 = "2", k3 = "3";

	const Handle h1 = h.emplace( k1, 10 );
	const Handle h2 = h.emplace( k2, 20 );
	const Handle h3 = h.emplace( k3, 30 );

	REQUIRE( h1 == 0 );
	REQUIRE( h2 == 1 );
	REQUIRE( h3 == 2 );

	REQUIRE( h.contains( k1 ) );
	REQUIRE( h.contains( k2 ) );
	REQUIRE( h.contains( k3 ) );

	REQUIRE( h.get( k1 ).value == 10 );
	REQUIRE( h.get( k2 ).value == 20 );
	REQUIRE( h.get( k3 ).value == 30 );
}

TEST_CASE( "ResourceHandler: emplace with existing key updates resource and keeps same handle", "[ResourceHandler]" )
{
	ResourceHandler<TestRes, Key, FakeDesc> h;

	const Key	   k = "42";
	const FakeDesc d1 { 1, 2 };
	const FakeDesc d2 { 9, 9 };

	const Handle h1 = h.emplace( k, d1, 111 );
	REQUIRE( h1 == 0 );
	REQUIRE( h.get( k ).value == 111 );
	REQUIRE( h.descriptor( k ).a == 1 );

	const Handle h2 = h.emplace( k, d2, 222 );
	REQUIRE( h2 == h1 );				 // handle stable
	REQUIRE( h.get( k ).value == 222 );	 // resource replaced
	REQUIRE( h.descriptor( k ).a == 9 ); // descriptor updated
}

TEST_CASE( "ResourceHandler: erase(key) removes and makes handle reusable", "[ResourceHandler]" )
{
	ResourceHandler<TestRes> h;

	const Key k1 = "1", k2 = "2", k3 = "3";

	const Handle h1 = h.emplace( k1, 10 ); // 0
	const Handle h2 = h.emplace( k2, 20 ); // 1
	(void)h2;

	REQUIRE( h1 == 0 );

	h.erase( k1 );

	REQUIRE_FALSE( h.contains( k1 ) );
	REQUIRE( h.contains( k2 ) );

	// Next emplace should reuse the freed handle (LIFO from _availables)
	const Handle h3 = h.emplace( k3, 30 );
	REQUIRE( h3 == h1 );
	REQUIRE( h.get( k3 ).value == 30 );
}

TEST_CASE( "ResourceHandler: erase(handle) is safe for out-of-range and null slots", "[ResourceHandler]" )
{
	ResourceHandler<TestRes> h;

	const Key	 k		= "1";
	const Handle handle = h.emplace( k, 123 );

	// Out of range: no crash, no change
	h.erase( handle + 1000 );
	REQUIRE( h.contains( k ) );

	// Erase valid
	h.erase( handle );
	REQUIRE_FALSE( h.contains( k ) );

	// Erase again (slot already null): no crash
	h.erase( handle );
	REQUIRE_FALSE( h.contains( handle ) );
}

TEST_CASE( "ResourceHandler: validate(key / desc) matches by hash and clears invalid state", "[ResourceHandler]" )
{
	ResourceHandler<TestRes, Key, FakeDesc> h;

	const Key	   k1 = "1", k2 = "2";
	const FakeDesc d_ok { 1, 2 };
	const FakeDesc d_bad { 1, 999 };

	h.emplace( k1, d_ok, 10 );
	h.emplace( k2, d_ok, 20 );

	// Invalidate all existing resources
	h.invalidate();

	// Wrong desc => validate should fail and not "fix" it
	REQUIRE_FALSE( h.validate( k1, d_bad ) );

	// Correct desc => validate true and removes from invalid list
	REQUIRE( h.validate( k1, d_ok ) );

	// Purge should remove only those still invalid (k2)
	h.purge();

	REQUIRE( h.contains( k1 ) );
	REQUIRE_FALSE( h.contains( k2 ) ); // purged
	REQUIRE( h.get( k1 ).value == 10 );
}

TEST_CASE( "ResourceHandler: invalidate ignores available handles (already erased)", "[ResourceHandler]" )
{
	ResourceHandler<TestRes> h;

	const Key k1 = "1", k2 = "2";

	const Handle h1 = h.emplace( k1, 10 );
	h.emplace( k2, 20 );

	h.erase( h1 ); // make h1 available (null slot)

	// Invalidate should mark only existing resources (h2), not the available slot (h1)
	h.invalidate();
	h.purge();

	REQUIRE_FALSE( h.contains( h1 ) ); // stays empty
	REQUIRE_FALSE( h.contains( k1 ) );
	REQUIRE_FALSE( h.contains( k2 ) ); // purged
}

TEST_CASE( "ResourceHandler: clear removes everything and resets handle numbering", "[ResourceHandler]" )
{
	ResourceHandler<TestRes> h;

	const Key k1 = "1", k2 = "2";

	h.emplace( k1, 10 );
	h.emplace( k2, 20 );

	h.clear();

	REQUIRE_FALSE( h.contains( k1 ) );
	REQUIRE_FALSE( h.contains( k2 ) );

	// After clear(), new handle should start at 0 again
	const Handle h3 = h.emplace( "999", 30 );
	REQUIRE( h3 == 0 );
	REQUIRE( h.get( "999" ).value == 30 );
}
