---
name: commit-message-style
description: "Messages de commit en minuscules sans préfixe ; refactor:/feat: réservés aux titres de PR"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-17T07:31:35.397Z
---

Message de commit : phrase simple en anglais, sans préfixe, ex. `rename preset and color types to App namespaces`. Les préfixes `refactor:` / `feat:` sont réservés aux titres de PR.

**Why:** correction de l'utilisateur (2026-12-17) quand j'ai proposé `refactor: …` pour un commit.

**How to apply:** quand l'utilisateur demande un commit (voir [[no-commit-without-request]]), proposer un message sans préfixe ; garder les préfixes pour les titres de PR.
