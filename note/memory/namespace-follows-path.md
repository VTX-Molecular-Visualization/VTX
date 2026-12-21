---
name: namespace-follows-path
description: "The namespace follows the file's folder tree, and the class takes the file's name (when the file holds a single class)"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-14T09:33:02.164Z
---

Project convention: the namespace mirrors the file's path, and the class takes the file's name. Example: `renderer/builder/state/camera.hpp` → `namespace VTX::Renderer::Builder::State { struct Camera }`, not `Builder::CameraState`. This applies at least when the file holds a single class. Stated on 2026-12-14.

**Why:** consistency with the rest of the project; the name can be read straight from the path.

**How to apply:** for every new file, derive the namespace from the folder and the type name from the file name. When the short name hides a type from an enclosing namespace (e.g. `State::Representation` vs `VTX::Renderer::Representation`), fully qualify the outer type. Related: [[singular-naming]].
