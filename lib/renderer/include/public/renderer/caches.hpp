#pragma once

#include "renderer/camera.hpp"
#include "renderer/color.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/graphics_config.hpp"
#include "renderer/representation.hpp"
#include <core/struct/mesh.hpp>
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <cstdint>
#include <map>
#include <span>
#include <unordered_map>
#include <util/ecs.hpp>
#include <util/math/bitset.hpp>
#include <util/types.hpp>
#include <util/uid.hpp>
#include <vector>

namespace VTX::Renderer
{
	// TODO: move to approriotate namespace.
	using Symbol		 = Core::ChemDB::Atom::SYMBOL;
	using Flag			 = uint8_t;
	using Indice		 = uint32_t;
	using IndexRange	 = Core::Struct::IndexRange;
	using IndexRangeList = Core::Struct::IndexRangeList;
	// TODO: move to approriotate namespace.
	enum struct E_ELEMENT_FLAGS : uint8_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		// Needed ?
		VISIBILITY = 1 << 0,
		SELECTION  = 1 << 1
	};

} // namespace VTX::Renderer

namespace VTX::Renderer::Cache
{
	struct Camera
	{
		VTX::Renderer::Camera camera;
		Vec3f				  position { 0.f };
		Mat4f				  matView { 1.f };
		Mat4f				  matProj { 1.f };
	};

	struct ColorLayout
	{
		Color::Layout				data;
		Color::GradientLayoutArray gradients = Color::makeGradientLayouts();
	};

	struct GraphicsConfig
	{
		VTX::Renderer::GraphicsConfig data;
	};

	struct Voxels
	{
		std::vector<Vec3f> mins;
		std::vector<Vec3f> maxs;
	};

	enum struct E_SYSTEM_DIRTY : uint8_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		NONE		   = 0,
		STRUCTURE	   = 1 << 0,
		DELETING	   = 1 << 1,
		TRANSFORM	   = 1 << 2,
		TRAJECTORY	   = 1 << 3,
		COLOR		   = 1 << 4,
		REPRESENTATION = 1 << 5,
		VISIBILITY	   = 1 << 6,
		SELECTION	   = 1 << 7,
		ALL			   = STRUCTURE | TRANSFORM | TRAJECTORY | COLOR | REPRESENTATION | VISIBILITY | SELECTION
	};

	enum struct E_REPRESENTATION_DIRTY : uint8_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		NONE	   = 0,
		PARAMETERS = 1 << 0,
		VISIBILITY = 1 << 1,
		ALL		   = PARAMETERS | VISIBILITY
	};

	enum struct E_RENDERER_DIRTY : uint16_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		NONE			  = 0,
		DRAW_RANGES		  = 1 << 0,
		GEOMETRY_CHUNKS	  = 1 << 1,
		EXTERNAL_PASSES	  = 1 << 2,
		COMMAND_BUFFER	  = 1 << 3,
		NEED_UPDATE		  = 1 << 4,
		GRAPH			  = 1 << 5,
		REPRESENTATIONS	  = 1 << 6,
		CAMERA			  = 1 << 7,
		MODELS			  = 1 << 8,
		COLOR_LAYOUT	  = 1 << 9,
		GRAPHICS_CONFIG	  = 1 << 10,
		VOXELS			  = 1 << 11,
		ENVIRONMENT		  = 1 << 12,
		MATERIAL_TEXTURES = 1 << 13,
		ALL = DRAW_RANGES | GEOMETRY_CHUNKS | EXTERNAL_PASSES | COMMAND_BUFFER | NEED_UPDATE | GRAPH | REPRESENTATIONS
			  | CAMERA | MODELS | COLOR_LAYOUT | GRAPHICS_CONFIG | VOXELS | ENVIRONMENT | MATERIAL_TEXTURES
	};

	struct System
	{
		// Owned.
		Mat4f transform { 1.f };

		// Views.
		struct Data
		{
			const Core::Struct::Topology * topology {};
			std::span<const Vec3f>		   trajectory;
			// TODO: delete and use gpu buffer?
			const Util::Math::Range<UID32> *						   atomUids {};
			const Util::Math::Range<UID32> *						   residueUids {};
			const std::unordered_map<E_COLOR_SCHEME, IndexRangeList> * colorSchemeAtoms {};
			const std::unordered_map<ColorIndex, IndexRangeList> *	   customColorAtoms {};
			const std::unordered_map<ColorIndex, IndexRangeList> *	   carbonCustomColorAtoms {};
			const std::unordered_map<E_COLOR_SCHEME_SECONDARY_STRUCTURE, IndexRangeList> *
																   colorSchemeSecondaryStructureResidues {};
			const std::unordered_map<ColorIndex, IndexRangeList> * customSecondaryStructureColorResidues {};
			// Ugly.
			const std::unordered_map<Entity, Desc::Handle> *				 representationHandles {};
			const std::unordered_map<Entity, Core::Struct::IndexRangeList> * presetAtoms {};
			const Util::Math::BitSet *										 visibility {};
			const Util::Math::BitSet *										 selection {};
			const std::map<Color::PropertyColor, IndexRangeList> *			 propertyColorAtoms {};
			const Core::Struct::Property *									 properties {};
		};

		Data data;

		// Computed.
		uint32_t modelIndex = 0;
	};

	struct Mesh
	{
		Mat4f transform { 1.f };

		const Core::Struct::Mesh * data = nullptr;

		uint32_t modelIndex = 0;
	};

	struct Representation
	{
		// View.
		struct Data
		{
			const VTX::Renderer::Representation * rep;
		};

		Data data;

		// Computed.
		bool showSphere;
		bool showCylinder;
		bool showRibbon;
		bool showSes;
	};
} // namespace VTX::Renderer::Cache
