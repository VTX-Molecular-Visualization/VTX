---
name: config-clamp-convention
description: "Les valeurs bornées (MIN/MAX) se clampent via une méthode clamp() sur la struct de config, appelée au chargement et dans les actions"
metadata:
  node_type: memory
  type: project
  originSessionId: 1606cb38-4638-49f9-9dac-48fed08ea9fb
  modified: 2026-11-26T17:05:07.478Z
---

Convention décidée le 2026-11-26 : chaque struct de configuration du renderer (SSAOConfig, Representation, Material, GraphicsConfig…) a une méthode `clamp()` qui ramène ses champs dans leurs constantes `*_MIN`/`*_MAX`. Elle est appelée dans `Detail::read` (chargement/import de preset) et à la fin des lambdas `patch` des actions `Change`.

**Why:** les valeurs arrivent par plusieurs chemins (JSON, API Python, UI) ; un seul point de bornage par struct couvre tout. Avant, seuls camera/controller/system bornaient, au cas par cas dans l'action.

**How to apply:** à terme, migrer aussi caméra, contrôleur et système vers ce système (ils seront persistés). Pour toute nouvelle valeur bornée, ajouter le clamp dans la struct plutôt que dans l'action.
