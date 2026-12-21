---
name: renderer-backend-roadmap
description: "Long-term renderer direction: Vulkan, path tracing, macOS, Slang and vertex pulling, to keep in mind for every renderer change"
metadata:
  node_type: memory
  type: project
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-14T13:37:28.732Z
---

Since 2026-12-09 the renderer must be prepared for new backends (Vulkan and path tracing) and move toward a GPU-driven architecture. The user also wants macOS, the move to Slang and vertex pulling planned for ahead of time.

**Why:** the current OpenGL 4.6 backend is not portable. macOS stops at GL 4.1 and has no CUDA, geometry shaders or tessellation shaders as used today. The user wants every cleanup to move toward this target rather than consolidate GL-specific code.

**How to apply:** in any renderer refactor, prefer the following:
- SSBO storage per attribute (SoA, packed) over VAO/vertex attributes;
- no new geometry or tessellation shaders;
- no new hard-coded GLSL bindings, since Slang will provide them through reflection;
- keep the CPU data derivation separate from the GPU upload;
- aim for a GPU-driven architecture: visibility, culling and indirect commands produced on the GPU by compute, without per-element CPU work.

The full phased plan (status, decisions, what remains) is in `/home/sguionni/.config/Claude/side-session-notes/local_07093f10-2466-442b-b778-2770e1d80961/renderer-plan.md`, and the GL coupling audit in `renderer-backend-audit.md` in the same folder: read them before any renderer work and keep them up to date. Related: [[renderer-macos-target]] (Vulkan 1.3 + native Metal decided 2026-12-14, replaces MoltenVK; constraints), [[renderer-builders-cleanup-todo]], [[macos-ci-not-blocking]].
