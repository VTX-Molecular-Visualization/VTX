# Ranger les App::Helper

Projet VTX (visualisation moléculaire, C++/EnTT/Qt). Répondre en français.

## Tâche

Ranger les fonctions de `App::Helper` (`lib/app/include/app/helper/*.hpp`, `lib/app/src/app/helper/*.cpp`) qui ne sont pas des requêtes de lecture dans l'ECS. Travail dans `/home/sguionni/Documents/VTX`, branche `refactor/app-helper-registry` (partie de `origin/dev`, vide). Ne pas changer de branche.

Règle : un `App::Helper` = une requête de lecture ECS. Un audit précédent estimait qu'environ 60 % des fonctions le sont. Groupes à sortir :
- I/O hors ECS : `helper/io` (fetch réseau, `writeCache`, URL/filename/validation d'id) et `helper/script` (`copyToUserDirectory`, `duplicate`, `isReadOnly`) ;
- parsing JSON : `property::detectType`, `readValues`, `getNames` ;
- calculs purs sur arguments : `aabb::compute`, `trajectory::getFrameWindow`, `resolveStorageFrameIndex`, `scene::getSystemName( Metadata )`, `property::getValue( PropertyValues, i )`, `system::countAssigned*`, `chemistry::find*ByName` (sur `Topology`) ;
- métadonnées de presets : `preset::VERSION`, `TYPE_NAME<T>`, `DEFAULT_NAME<T>` ;
- écritures : `aabb::invalidate*`, `system::invalidateAtomGrid` (marqueurs `Stale*`). `aabb::get` / `system::getAtomGrid` (lecture + cache mémoïsé) jugés limites mais défendables.

Étape 1, sans modifier de code : revérifier l'audit sur le code actuel (il date d'avant la PR #92, mergée), lister les appelants de chaque fonction, puis proposer une destination pour chaque groupe (fichier, namespace, module). Attendre l'accord avant toute modification, puis appliquer groupe par groupe.

Terminé quand chaque groupe validé est déplacé, tous les appelants (app, ui, python bindings, tests, `script/python_api_doc.py` si des noms exposés changent) sont à jour, et qu'il ne reste dans `App::Helper` que des requêtes de lecture ECS.

## Conventions

- Ne jamais compiler. Sources collectées par GLOB : signaler qu'il faut relancer CMake après ajout, déplacement ou suppression.
- Ne jamais commiter, pousser ou toucher à GitHub sans demande. Commits en minuscules sans préfixe ; `refactor:` / `feat:` pour les titres de PR ; pas de Co-Authored-By.
- Éditer directement dans le checkout, jamais de worktree. `mv` / `rm` pour déplacer et supprimer.
- Pas de commentaires ajoutés ni reformulés. `not`, mais `&&` / `||`. Pas de `if` avec init-statement. `uint` (sauf renderer). `TypeMax<T>`. Pas de QSS.
- Noms au singulier ; namespace = arborescence ; une classe par fichier ; un `.cpp` du même nom que son `.hpp`, jamais plusieurs `.cpp` pour un `.hpp`.
- Composant ECS = stockage ; logique dans updater ou action ; helper = requête de lecture ECS.
- 120 colonnes (tab = 4), alignement à la main (tabs puis espaces).
- Python : ne binder que ce qui est faisable via l'UI.
- Remarques de review : proposer puis attendre l'accord.
