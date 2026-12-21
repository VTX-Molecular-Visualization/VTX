---
name: python-binding-ui-parity
description: "Ne binder en Python que ce qui est faisable via l'UI"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 16ce82cb-a25a-4bc7-afed-6f2558e0c67c
  modified: 2026-12-01T21:52:12.622Z
---

Le binding Python n'expose que des fonctionnalités déjà accessibles depuis l'UI (pas d'API Python « en avance » sur l'interface).

**Why:** décision de l'utilisateur (2026-12-01) lors de l'ajout des propriétés custom : pas de création de propriété ni d'écriture en batch côté Python tant que l'UI ne le permet pas.

**How to apply:** avant de proposer un nouveau binding, vérifier qu'une action équivalente existe dans l'UI ; sinon, ne pas le proposer.
