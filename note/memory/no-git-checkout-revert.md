---
name: no-git-checkout-revert
description: Ne jamais annuler un changement avec git checkout -- fichier ; retirer seulement ses propres lignes après un git diff frais
metadata:
  node_type: memory
  type: feedback
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-17T14:10:01.705Z
---

Pour défaire une de mes modifications, ne jamais lancer `git checkout -- <fichier>` (ni `git restore`) : l'utilisateur édite le même checkout en parallèle et ses changements non commités sont perdus. Le 2026-12-17, revenir sur une exception CMake dans `lib/util/cmake/library.cmake` a aussi annulé sa suppression de `assimp::assimp` (déplacement d'assimp vers IO), et la CI Windows a cassé après son commit.

**Why:** le checkout est partagé avec l'utilisateur ([[edit-user-checkout-directly]]) ; un fichier peut contenir ses modifications faites entre deux de mes tours.
**How to apply:** relancer `git diff <fichier>` juste avant, puis retirer uniquement mes lignes avec Edit/sed ; si le diff montre autre chose que mon changement, le dire.
