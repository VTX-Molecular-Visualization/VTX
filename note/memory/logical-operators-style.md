---
name: logical-operators-style
description: "C++ style VTX — `not` autorisé, mais `&&` / `||` au lieu de `and` / `or`"
metadata:
  node_type: memory
  type: feedback
  originSessionId: d88ee555-f85d-48b9-80de-c5f55d864774
  modified: 2026-11-26T02:09:07.677Z
---

Dans le code C++ de VTX, utiliser `not` pour la négation, mais toujours `&&` et `||` (jamais `and` / `or`).

**Why:** convention de l'utilisateur ; seul `not` est accepté en mot-clé alternatif.
**How to apply:** à chaque condition écrite ou modifiée dans le code C++ du projet.
