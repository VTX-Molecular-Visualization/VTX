---
name: ecs-component-storage-only
description: "Les composants ECS de l'app ne sont que du stockage ; la logique métier va dans une action, factorisée au besoin dans un helper"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-16T16:55:05.324Z
---

Un composant ECS (`app/system/*.hpp` etc.) reste un espace de stockage : pas de logique métier dedans ni dans un `.cpp` associé. La logique métier va dans une action, et quand elle est partagée elle est factorisée dans un helper (`app/helper/*`).

**Why:** règle d'architecture de l'utilisateur (2026-12-17), rappelée quand j'ai proposé de mettre la résolution des couleurs dans `system/color.cpp`.

Précision de l'utilisateur : un `App::Helper` est en général une requête de lecture dans l'ECS, pas un endroit pour du calcul métier.

Précision du 2026-12-17 : les **définitions** (enums, constantes, types, tables de données) vont avec le composant concerné ; la **logique** va ailleurs (updater, action). Les accesseurs qui ne font qu'organiser les données du composant (ex. `getChainColor` = offset + modulo dans le layout) sont acceptés dans le composant. `app/scene/` ne contient que des composants d'instance.

**How to apply:** logique métier dans l'action ou l'updater qui l'utilise (ex. résolution des couleurs dans `SystemUpdater`) ; ne pas créer de helper pour du calcul pur ; les types qui décrivent les données (enums utilisés comme clés) peuvent rester à côté du composant. Ne pas prendre les petites fonctions déjà présentes dans certains composants comme modèle. Voir [[system-updater-storage-flag-todo]].
