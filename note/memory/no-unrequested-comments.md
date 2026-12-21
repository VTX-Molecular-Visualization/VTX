---
name: no-unrequested-comments
description: Ne pas ajouter de commentaires dans le code de sa propre initiative (VTX)
metadata:
  node_type: memory
  type: feedback
  originSessionId: 4f6128b8-82a0-4097-b1b4-2b3062d4a228
  modified: 2026-11-24T23:13:08.356Z
---

Ne jamais ajouter de commentaires dans le code (inline, de bloc, doc `@brief`) ni reformuler les commentaires existants, sauf demande explicite.

**Why:** l'utilisateur l'a demandé explicitement après que j'ai ajouté des commentaires explicatifs dans action/selection.cpp et action/system.cpp/hpp.

**How to apply:** lors de modifs de code, garder les commentaires existants tels quels (même wording) et n'en écrire aucun nouveau ; mettre les explications dans la réponse au chat. Voir aussi [[no-compile]].
