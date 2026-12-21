---
name: renderer-transparency-wip
description: "Transparence du renderer (branche feat/renderer-transparency) : état, architecture et plan dans note/HANDOVER_TRANSPARENCY.md"
metadata:
  node_type: memory
  type: project
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-21T08:53:17.201Z
---

Chantier transparence sur `feat/renderer-transparency` (commit wip `46a9ec613`, 2026-12-19) : couche avant exacte + WBOIT, opacité par primitive de la représentation. Le détail (passes, shaders, limites, plan ordonné) est dans `note/HANDOVER_TRANSPARENCY.md`, écrit le 2026-12-21 pour reprendre sur une autre machine.

**Why:** l'utilisateur change de machine et veut garder le contexte et le plan.

**How to apply:** relire cette note avant toute suite du chantier ; prochaine étape = test des primitives transparentes, puis deux structs FrontOutput, puis pré-passe enrichie (outline, sélection, picking ; SES pickable plus tard). Lié à [[renderer-backend-roadmap]].
