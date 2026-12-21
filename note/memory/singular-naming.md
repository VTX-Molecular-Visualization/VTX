---
name: singular-naming
description: "Noms de types/fichiers au singulier, même pour un conteneur de plusieurs valeurs"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 16ce82cb-a25a-4bc7-afed-6f2558e0c67c
  modified: 2026-12-01T10:58:14.204Z
---

Nommer les types et fichiers au singulier (`Property`, `property.hpp`), même quand la struct contient plusieurs valeurs (ex. une map de propriétés).

**Why:** convention d'équipe sur VTX, l'utilisateur a corrigé `Properties` en `Property`.

**How to apply:** pour tout nouveau component/struct/fichier, proposer le nom au singulier.
