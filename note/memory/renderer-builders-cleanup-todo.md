---
name: renderer-builders-cleanup-todo
description: "Renderer builder cleanup: phase 1 merged (#84), phase 2 (backend-agnostic context) merged; remaining items listed"
metadata:
  type: project
---

Phase 1 is merged (#84). It covered:
- splitting `system_build.hpp` into `builder/system/*` and `builder/state/*` (hpp/cpp);
- generic layouts (`Desc::sizeOf`, `AttributeLayout<E>`);
- `_flushDirty` moved to `renderer_flush.cpp` and split into steps.

Still to do:
- `post_process/*.hpp` are still header-only. They will be rewritten when moving to Slang.
- The GLSL factoring of `readPackedAtom*` (a `READ_PACKED` macro) was dropped in favour of Slang.
- Per-system range duplication: `BaseLayout::_ranges` and `BaseGeometry` (`vertexFirst`/`vertexCount`, its own bump allocator) track the same allocation. Merge them into one allocation per system and per domain (atoms, residues), during the vertex pulling phase. Later on, a sub-allocator with a free list so that removing a system does not trigger a full refresh. Since #92 this also matters for SES: offsets change when `_impl.systems` (unordered_map) is re-registered, which forces SES recomputation.

**Why:** accumulated debt, and preparation for new backends ([[renderer-backend-roadmap]]).
**How to apply:** propose before changing anything ([[propose-review-fixes]]); one PR per phase.
