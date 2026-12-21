---
name: no-qss
description: "Ne jamais utiliser de stylesheet Qt (setStyleSheet / QSS) dans l'UI"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 16ce82cb-a25a-4bc7-afed-6f2558e0c67c
  modified: 2026-12-02T11:43:45.595Z
---

Jamais de `setStyleSheet` ni de QSS dans le code UI : VTX n'embarque pas le moteur QSS de Qt. Styler via palette (`QPalette`), polices, ou couleurs fournies par le StyleManager.

**Why:** l'utilisateur l'a refusé le 2026-12-02 (« on embarque pas le moteur QSS de Qt »).

**How to apply:** pour colorer un widget, passer par sa palette ou par le dessin ; ne pas proposer de stylesheet comme solution.
