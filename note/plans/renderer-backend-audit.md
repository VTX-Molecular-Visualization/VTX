# Renderer audit: OpenGL coupling and backend preparation (2026-12-09)

Session: renderer builder cleanup (worktree sleepy-elbakyan-5ec10d, base dev c781880ba).

## Already backend-neutral
- CommandBuffer (trivially copyable payloads, per-pass ranges, noexcept dispatch, Null executor).
- Desc enums for usage, frequency and chunks; BufferRef chunking; RenderGraph::build validation; ResourcePool.
- InteropBufferMapping (void* + size); ses_cuda only sees device pointers.
- BinaryBuffer std140/std430 rules (also valid for Vulkan GLSL).
- The indirect record layout matches VkDraw*IndirectCommand (count at offset 0, commands at 16, stride 32).
- The dirty-flag flow in Renderer.

## GL assumptions outside the backend (file:line relative to lib/renderer)
- API/context:
  - OPENGL_MAJOR/MINOR in Desc (descriptors.hpp:29).
  - ExternalContextInfo holds getProcAddress, swapBuffers and defaultFramebuffer.
  - setOpenGL / _onOpenGLSet / setDefaultFramebuffer(uint32).
  - context_wrapper.cpp uses `is_same_v<T, Backend::OpenGL>` in 7 places, so a new backend would be a silent no-op.
- UI: QOpenGLWidget, makeCurrent, defaultFramebufferObject (ui/qt application.cpp:240-266, opengl_renderer.cpp).
- Shaders:
  - Raw GLSL 460 with a custom #include; stages are discovered by directory.
  - Geometry and tessellation stages (ribbons use patches).
  - glPatchParameteri(4) is global (opengl.cpp:359) and appears in no descriptor.
  - gl_DepthRange/gl_FragCoord in computeDepth; gl_DrawID.
- Bindings:
  - Fixed numbers rely on GL's separate binding spaces: UBO 12-15, SSBO 1-10, samplers 0-10. shading/common.glsl uses samplers 0-10 plus a UBO at 11.
  - Implicit rule: texture inputs are numbered 0..N and the program UBO gets N (opengl.cpp:1185-1226).
  - Per-program UBOs are built from UniformValue lists, then filled by hand with BinaryBuffer140 in post_process/*.hpp.
  - The *_READABLE draw payloads carry the SSBO binding.
- Buffers:
  - setBuffer<T>(ref, n) with a nullptr span means an immediate reallocation, followed by a command buffer rebuild.
- Sync:
  - E_MEMORY_BARRIER mirrors the GL bits and has no stages.
  - Ordering between passes is implicit.
  - The SES external pass is a uintptr_t callback; CUDA map/compute/sync/unmap runs inline.
- Conventions:
  - GL clip space with z in [-1,1] (camera.hpp:85,95).
  - Picking and snapshot assume a bottom-left origin (renderer.cpp:210,300).
  - E_FORMAT uses GL names.

## Path tracing: what is missing
- No scene description separate from the raster passes. The Models SSBO only holds modelView; world transforms exist on the CPU only.
- Sphere radii are computed in the shader; cylinders are index pairs; ribbons are tessellated on the GPU; colors are palette indices on the GPU.
- SES patches exist only in GL buffers written by CUDA.
- A single global Material lives in ShadingConfig and is applied in deferred screen space.
- E_INTEROP_API::OPTIX exists but nothing uses it.

## Added constraints (user, 2026-12-09): macOS, Slang, vertex pulling
- Shader stages: 15 vert, 34 frag, 10 geom (sphere, cylinder, voxel, ssesdf x3, sesdf x4), 1 tesc + 1 tese (ribbon), 14 comp (ses/meshed, not used by the CUDA SES path).
- SES today requires CUDA (`#ifdef VTX_CUDA_ENABLED` in ses.cpp), so there is no SES on macOS.
- Fixed-function vertex attributes are used by about 9 shaders (layout/atom.glsl, layout/ribbon.glsl, the sesdf *_patch.vert, triangle, voxel, line, shading).

## GPU-driven: current state (checked 2026-12-09)
- Already in place:
  - `glMultiDraw*IndirectCount`, one call per geometry type (executor/opengl.hpp:163-251), with the count read from the GPU buffer at offset 0.
  - Per-draw records are read in the shader (`gl_DrawID` -> idModel, `*_READABLE` payloads).
  - `DispatchIndirect` exists.
- Still on the CPU:
  - The draw records are built on the CPU (`Geometries::buildDrawRanges` -> `toDrawIndexedIndirectCommands`, one record per system and per type).
  - Visibility is applied by rebuilding index lists on the CPU (`Sphere::setVisibility` puts the visible atoms into an index buffer, then the whole thing is uploaded), likewise for cylinders and ribbons.
  - There is no GPU culling (frustum/occlusion) and no LOD.
- Missing pieces:
  - A compute pass that compacts visible elements (visibility/representation/flag SSBOs -> index list + count) and writes the indirect commands.
  - Explicit compute->indirect barriers (phase 4).
  - macOS/MoltenVK: avoid indirect *count* (fixed capacity + instanceCount=0) and gl_DrawID (put the record index in firstInstance), see memory renderer-macos-target.
