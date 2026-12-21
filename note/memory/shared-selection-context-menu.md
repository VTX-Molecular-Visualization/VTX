---
name: shared-selection-context-menu
description: "Cible UI VTX — un seul menu contextuel (Menu::Selection) pour tous les éléments sélectionnés, synchro avec la menubar"
metadata:
  node_type: memory
  type: project
  originSessionId: 79417f57-13be-4f7e-8a2e-4aa787a4515b
  modified: 2026-12-01T03:37:36.698Z
---

À terme, le menu contextuel sera partagé pour tous les éléments sélectionnés (comme l'Inspector à droite) : un seul `Menu::Selection`, le même que l'entrée « Selection » de la menubar, toujours synchro avec la sélection du tree. Décision exprimée le 2026-11-30 sur la branche feat/mesh-material-reader.

**Why:** éviter des menus locaux par type d'élément qui divergent de la menubar.

**How to apply:** ne pas multiplier les menus contextuels locaux ; faire passer les nouveaux types d'éléments par `Menu::Selection` et les handlers UI `selection.*`. Pour les meshs, la sélection reste côté UI (`SelectionManager`, groupe MESH) : pas de composant de sélection côté App, l'utilisateur ne veut pas exposer cette feature (Python etc.), elle est volontairement un peu cachée.
