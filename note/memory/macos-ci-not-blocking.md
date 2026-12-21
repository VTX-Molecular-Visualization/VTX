---
name: macos-ci-not-blocking
description: "La CI macOS ne tourne que sur une branche de test, la portabilité macOS n'est pas un critère de review pour l'instant"
metadata:
  node_type: memory
  type: project
  originSessionId: 16ce82cb-a25a-4bc7-afed-6f2558e0c67c
  modified: 2026-12-01T19:32:09.743Z
---

La CI macOS n'est active que sur une branche de test (`build/macos`). Les risques de portabilité spécifiques à macOS/libc++ (ex. `std::from_chars` flottant) ne sont pas à remonter comme bloquants.

**Why:** l'utilisateur l'a précisé le 2026-12-01 lors d'une review.

**How to apply:** en review, ne pas signaler les problèmes de compatibilité macOS sauf demande explicite.
