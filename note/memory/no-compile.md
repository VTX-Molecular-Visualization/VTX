---
name: no-compile
description: "Ne pas lancer de compilation (make/cmake build) après une modif dans VTX ; l'utilisateur compile lui-même"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 1a032108-1a99-48c4-9083-bd6f5363a7be
  modified: 2026-11-20T22:37:57.407Z
---

Ne pas compiler le projet VTX après avoir modifié du code, même pour « vérifier ».

**Why:** L'utilisateur l'a demandé explicitement (« Arrête de compiler à chaque fois, c'est mon taff »). Les builds sont longs et il préfère les gérer lui-même.

**How to apply:** S'arrêter après l'édition et lui signaler que la modif n'a pas été compilée. Ne pas mettre d'étape « Vérifier la compilation » dans le plan.
