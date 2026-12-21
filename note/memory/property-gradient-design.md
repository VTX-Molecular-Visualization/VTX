---
name: property-gradient-design
description: "Choix de design pour colorer atomes/résidus par propriété JSON (palette paginée uint16, pages de colormaps préremplies)"
metadata:
  node_type: memory
  type: project
  originSessionId: 29ac78ef-4bb7-434a-af32-bf33522e7f53
  modified: 2026-12-07T04:10:08.367Z
---

Décidé le 2026-12-05 : la coloration par propriété passe par une **palette paginée** — l'index couleur GPU passe de uint8 à uint16 (page × 256 + entrée), page 0 = color layout actuel, pages suivantes = colormaps préremplies (viridis, plasma, coolwarm…). Le CPU calcule l'entrée de page depuis la valeur (plage min/max auto), le shader ne fait qu'un lookup.

Écartés : RGBA/vec4 par atome (le layout indexé existe justement pour économiser la VRAM), propriétés envoyées au GPU, bits de flag comme sélecteur de page (couplage couleur/flags), mix GLSL a/b/t (même précision effective qu'une page, consomme des slots de palette).

**Why:** +1 octet/atome seulement, couleur indépendante des flags, interpolation précalculable (OKLab), n'importe quelle colormap.
Le dégradé par propriété est un color scheme exclusif comme les autres (`E_COLOR_SCHEME::PROPERTY` + clé `Renderer::Color::PropertyColor { property, scope, gradient }` → plages, sur le modèle de CUSTOM). Rien de calculé n'est stocké : comme pour les autres schemes, le builder renderer calcule les index au moment de l'upload (min/max auto sur les plages, valeurs absentes → gris unknown page 0) ; il lit les valeurs via `Core::Struct::Property` (type déplacé de l'App vers core le 2026-12-07). Pas de variante structure secondaire (retirée, sans intérêt pour l'instant). min/max réglables par l'utilisateur : prévu plus tard, pas maintenant.

**How to apply:** pas d'éditeur de seuils dans un premier temps — choix propriété + colormap depuis le menu Color scheme ; seuils exacts (type pLDDT) = étape ultérieure ; respecter [[python-binding-ui-parity]].
