---
name: propose-review-fixes
description: "Pour un retour de review collé, proposer le correctif et attendre l'accord avant de modifier le code"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 16ce82cb-a25a-4bc7-afed-6f2558e0c67c
  modified: 2026-12-02T02:43:04.532Z
---

Quand l'utilisateur colle une remarque de review, vérifier qu'elle est fondée puis **proposer** le correctif ; ne modifier le code qu'après son accord.

**Why:** le 2026-12-02, j'ai corrigé seul une remarque sur les noms en double dans la dialog d'import ; le fix (côté UI) ne couvrait pas l'import Python, l'utilisateur voulait une correction côté App.

**How to apply:** pour chaque remarque : verdict (fondée / non), cause, correctif proposé avec l'endroit (App/UI/Util) et ses effets sur les autres chemins (UI, Python), puis attendre.
