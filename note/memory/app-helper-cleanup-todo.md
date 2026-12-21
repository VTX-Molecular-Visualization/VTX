---
name: app-helper-cleanup-todo
description: À faire plus tard (PR séparée) — ranger les App::Helper qui ne sont pas des requêtes de lecture ECS
metadata:
  node_type: memory
  type: project
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-16T17:01:02.510Z
---

Audit du 2026-12-17 : un `App::Helper` doit être une requête de lecture dans l'ECS ([[ecs-component-storage-only]]). Environ 60 % des fonctions le sont ; à ranger plus tard, dans une PR séparée de celle du cache renderer ([[system-updater-storage-flag-todo]]) :
- I/O hors ECS : `helper/io` (fetch réseau, writeCache, URL/filename/validation d'id) et `helper/script` (copyToUserDirectory, duplicate, isReadOnly) ;
- parsing JSON : `property::detectType`, `readValues`, `getNames` ;
- calculs purs sur arguments : `aabb::compute`, `trajectory::getFrameWindow`, `resolveStorageFrameIndex`, `scene::getSystemName( Metadata )`, `property::getValue( PropertyValues, i )`, `system::countAssigned*`, `chemistry::find*ByName` (sur Topology) ;
- métadonnées : `preset::VERSION`, `TYPE_NAME<T>`, `DEFAULT_NAME<T>` ;
- écritures : `aabb::invalidate*`, `system::invalidateAtomGrid` (marqueurs Stale*). `aabb::get` / `system::getAtomGrid` (lecture + cache mémoïsé) jugés limites mais défendables.

**Why:** l'utilisateur a validé le constat et veut le traiter « plus tard ».
**How to apply:** le reproposer une fois la PR du cache / SystemSource terminée ; la destination de chaque groupe (services, parsing, module métier…) reste à décider avec lui.
