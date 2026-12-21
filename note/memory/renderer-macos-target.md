---
name: renderer-macos-target
description: "Renderer backends: Vulkan 1.3 (Windows/Linux) + native Metal (macOS), OpenGL kept as long-term fallback; shader constraints = Vulkan ∩ Metal"
metadata:
  node_type: memory
  type: project
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-14T13:37:33.555Z
---

Decided on 2026-12-14, replacing the earlier "Vulkan + MoltenVK" decision of 2026-12-09:
- **Vulkan 1.3 is required** on Windows and Linux.
- **macOS gets a native Metal backend**, written with metal-cpp.
- **OpenGL 4.6 stays long term as a fallback** on Windows/Linux (decided 2026-12-14, replaces "frozen then removed"): Vulkan, then OpenGL, then Null, with features allowed to degrade on OpenGL. It keeps the GLSL target.
- **Path tracing** runs on Vulkan RT and Metal RT; OptiX is optional.
- **Shaders** are written in Slang. `ParameterBlock` maps to a descriptor set on Vulkan and to an argument buffer on Metal.

**Why:** MoltenVK has neither acceleration structures nor ray query, so path tracing would never run on macOS. Metal also provides mesh shaders, indirect command buffers and ray tracing natively. macOS stops at OpenGL 4.1.

**How to apply:** in the renderer, only use what both Vulkan and Metal support:
- no geometry or tessellation shaders, `gl_DepthRange`, 3-channel formats or CUDA;
- vertex pulling for geometry input;
- `firstInstance` rather than `gl_DrawID`, read explicitly through `BaseInstance`;
- a fixed command capacity rather than an indirect *count*.

Design the abstraction for explicit APIs first. Vulkan 1.4 features and extensions are detected, never required. The full plan is in the side-session notes (`renderer-plan.md`). This does not contradict [[macos-ci-not-blocking]]. Related: [[renderer-backend-roadmap]].
