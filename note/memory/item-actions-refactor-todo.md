---
name: item-actions-refactor-todo
description: PR #82 mergée (actions par item) ; reste proposé : chaînes if constexpr de Change<E_*_VALUES, T>
metadata:
  node_type: memory
  type: project
  originSessionId: 29ac78ef-4bb7-434a-af32-bf33522e7f53
  modified: 2026-12-08T09:53:32.594Z
---

Fait le 2026-12-08 sur la branche `refactor/app-actions`, PR #82 mergée le 2026-12-08. Inclut aussi `RangeList::addRange` en recherche binaire (`std::partition_point`).

- Actions `Color::Add`, `Color::AddSecondaryStructure`, `Selection::SetSelected`, `Visibility::SetVisible`, `Representation::Add` non template, `E_SYSTEM_ITEM` au runtime, seule forme de plages `const IndexRangeList &`.
- `getAtomRangeList` / `getResidueRangeList` n'existent plus qu'en version runtime ; helpers `_getItemAtoms`, `_isAtomRangesRoot`, `_isResidueRangesRoot`, `App::System::forEachAtomRangeList`.
- Décisions : les constructeurs de `RangeList` restent `explicit` (conversion implicite Index → RangeList refusée : `bool`/`ColorIndex` passeraient en silence) ; pas de surcharge de confort `Index`.
- Item non géré (BOND) : les mappers lèvent `std::invalid_argument` ; les requêtes (`getVisibleState`…) lèvent aussi au lieu de renvoyer leur défaut — remarque de review volontairement non corrigée, aucun appelant ne construit de vue BOND.
- `getVisibleState`/`getSelectionState` unifiés via `_getItemAtoms` (sans changement de comportement : `BitSet::test( Range )` vide renvoie déjà false).
- Proposé mais non fait : remplacer les chaînes `if constexpr` de `Change<E_*_VALUES, T>` (GraphicsConfig/Representation/Material) — chantier à part.

**Why:** chaque famille d'actions empilait template × formes de plages × variantes.
**How to apply:** à la reprise, vérifier l'état de la PR ; regrouper les suites avec [[renderer-builders-cleanup-todo]] et [[packed-buffer-automation-todo]].
