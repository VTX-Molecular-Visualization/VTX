---
name: uint-alias
description: "Utiliser l'alias `uint` (util/types.hpp) plutôt que `uint32_t`, sauf dans le renderer"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 1606cb38-4638-49f9-9dac-48fed08ea9fb
  modified: 2026-11-26T02:59:35.433Z
---

Dans VTX, écrire `uint` (alias de `uint32_t` défini dans `util/types.hpp`) et inclure `util/types.hpp` plutôt que `<cstdint>`. `uint32_t` est réservé au renderer.

**Why:** l'utilisateur garde `uint32_t` dans le renderer pour la lisibilité (taille explicite côté GPU) ; ailleurs, `uint` est la convention du projet.

**How to apply:** hors de `lib/renderer`, déclarer les entiers non signés en `uint`, y compris dans les `get<uint>()` JSON et les types de retour de lambdas.
