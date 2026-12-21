---
name: hpp-cpp-split-preference
description: "Split hpp/cpp as much as possible, but never at the cost of the design (a generic template stays header-only)"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-14T07:35:38.270Z
---

Put implementations in a .cpp whenever it comes naturally. A generic or template type can stay header-only: do not add an extra class (for example a non-template base) just to get a .cpp. Said on 2026-12-14 about BaseLayout + AttributeLayout<E>, which were merged into a single header-only BaseLayout<E>.

**Why:** the hpp/cpp split exists for readability; it is not an implementation constraint.

Convention ferme (2026-12-17) : un `.cpp` porte le même nom que son `.hpp`, et jamais plusieurs `.cpp` pour un même `.hpp` (refus de `system/color.hpp` + `color_gradient.cpp`).

**How to apply:** keep non-template code in .cpp files. For a template, prefer a single simple class over a hierarchy built only to move code into a .cpp. Related: [[renderer-builders-cleanup-todo]].
