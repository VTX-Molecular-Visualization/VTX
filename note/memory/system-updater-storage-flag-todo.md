---
name: system-updater-storage-flag-todo
description: Fait (PR #92 mergée le 2026-12-17) — pull via Renderer::Source, métier couleur dans l'app ; restes listés en fin de fichier
metadata:
  node_type: memory
  type: project
  originSessionId: 29ac78ef-4bb7-434a-af32-bf33522e7f53
  modified: 2026-12-07T23:06:51.992Z
---

Demandé le 2026-12-07 : rediscuter plus tard du mécanisme `_propertyAdded` (ex-`bool _propertyConstructed`) de `App::Pass::SystemUpdater`.

Contexte : `Cache::System::Data` garde des pointeurs bruts vers les composants EnTT ; `Property` est créé tardivement (import / `Action::Property::Set`), ce qui peut réallouer le stockage EnTT et invalider les pointeurs des autres systèmes. `_onConstructProperty` lève le drapeau, `update()` repatche tous les systèmes comme pour un ajout/suppression (`systemChanged`), puis le remet à false. `on_update<Property>` ne fait que marquer `E_SYSTEM_DIRTY::COLOR`.

Depuis le 2026-12-08 (remarques de review) : le booléen est devenu `std::vector<Entity> _propertyAdded` (entités dont le `Property` vient d'être créé). Le repatch reste global si la liste n'est pas vide, mais `E_SYSTEM_DIRTY::COLOR` n'est marqué, juste après ce repatch, que pour ces entités si elles sont colorées par propriété — sinon un recalcul fait avant le repatch, avec `properties == nullptr`, laisserait les couleurs en gris.

Pistes évoquées : renommer en `_propertyStorageChanged`, ou un drapeau général `_storageChanged` si d'autres composants tardifs sont référencés par le cache ; plus largement, la question des pointeurs bruts vers les composants dans le cache renderer.

Décision du 2026-12-16 : remplacer les pointeurs de `Cache::System::Data` (et `Cache::Representation` / `Cache::Mesh`) par une interface de pull définie par le renderer (`SystemSource` : `fillColors`, `fillFlags`, `fillRepresentations`, `topology`…), implémentée par l'app, résolue par clé opaque (entité) au flush, uniquement sur dirty. Conséquences attendues : suppression de `_getSystemData`, `patchSystem`/`patchRepresentation`, du repatch global et de `_propertyAdded` ; les règles couleurs/presets (`builder/system/*`) passent côté app. PR dédiée, après la #90.

Précisions du 2026-12-17 (branche refactor/system-updater-renderer-cache) : pas de classe source séparée, `SystemUpdater` implémente `Renderer::SystemSource` et `MeshUpdater` une `MeshSource` ; règles de couleur dans un helper app sans état. API du renderer indexée par `SourceKey` (valeur complète de l'entité) : plus de maps entité→handle ni de files d'attente dans les updaters. Règle unique côté renderer : clé = identité ; handle stable (slot réutilisé, tableau GPU dense avec valeur par défaut dans les trous) uniquement pour ce que le GPU indexe — `Impl::models` (transform, systèmes + meshes) et les représentations (uint8, erreur explicite au-delà de 255) ; `modelIndex`/`assignIndexes` supprimés. `Representation` copiée par valeur, positions en pull.

Dans la même PR : tout le métier couleur passe dans l'app (schémas, organisation et tables par défaut du layout, getColorIndex/carbone, dégradés, PropertyColor, accessibilité) ; le renderer ne garde que le tableau du layout (palette) et `PaletteIndex`. `Representation` reste dans le renderer (très lié au rendu, comme les graphics configs). Pull par interface virtuelle pure (pas de struct de std::function).

Résolution des couleurs (ex-`buildColors`, propriétés, structure secondaire) : tout dans `SystemUpdater` pour le moment (choix utilisateur 2026-12-17), ni composant (stockage), ni helper (= requêtes de lecture ECS).

Emplacement validé : `renderer/source/{key,system,mesh}.hpp` → `Renderer::Source::Key` / `::System` / `::Mesh` ; `SystemUpdater : public Renderer::Source::System`, `MeshUpdater : public Renderer::Source::Mesh`, enregistrés via `setSystemSource` / `setMeshSource`. `caches.hpp` est dissous : `E_SYSTEM_DIRTY` dans `source/system.hpp` (seul symbole encore utilisé par l'app) ; `E_REPRESENTATION_DIRTY` plus public (`setRepresentation` marque dirty) ; `E_RENDERER_DIRTY` dans `renderer_impl.hpp` ; un header privé par cache (`include/private/renderer/cache/{system,mesh,representation,camera,palette,voxel,model}.hpp`) ; wrapper `Cache::GraphicsConfig` supprimé ; alias Symbol/IndexRange(List) remplacés par les types Core ; `Flag`/`Indice`/`E_ELEMENT_FLAGS` privés près des layouts.

Rangement couleur validé le 2026-12-17 (implémenté sur la branche) : `E_COLOR_SCHEME*`, `E_GRADIENT_SCALE`, `PropertyColor` dans `App::System` ; les tables de dégradés codées en dur n'ont rien à faire avec un composant : `E_GRADIENT`, `GRADIENT_SIZE/COUNT`, `FIRST_DIVERGING_GRADIENT`, `getGradientColors/Name` dans `util/color/gradient.{hpp,cpp}` (`Util::Color`) ; `E_GRADIENT_SCALE` et `PropertyColor` restent dans `App::System` ; le layout devient `App::Preset::ColorLayout` dans `app/preset/color_layout.hpp` (offsets, `E_LAYOUT_COLOR_INDEX`, accesseurs) avec sa sérialisation dans `app/serialization/preset.hpp` ; `getColorIndex`/carbone/`getPaletteIndex` dans `SystemUpdater`, accessibilité et pages de dégradés dans `SceneUpdater`. Le renderer ne garde que `ColorIndex`, `PaletteIndex`, `Color::Page`, `PAGE_SIZE`/`PAGE_COUNT` et `setPalette( pages, firstPage )`. Fichiers pont validés et faits : `app/preset/{graphics_config,material,representation}.hpp` (alias `App::Preset::X = Renderer::X`) ; l'app et l'UI nomment tous les presets `App::Preset::X`. Le script `python_api_doc.py` garde les noms `VTX::Renderer::…` pour ces alias (typeid résout l'alias).

PR #92 mergée le 2026-12-17 (`ee7e19c1a`). Restes non traités :
- `setSystemSource` / `setMeshSource` (+ unset) : le renderer garde des pointeurs vers les updaters ; piste recommandée : passer les sources à `render( … )` / au flush, plus aucun pointeur stocké (refusé pour la #92, « juste le 1 ») ;
- ordre d'enregistrement des systèmes : `_impl.systems` est un `unordered_map`, un ajout peut réordonner les offsets d'atomes ; correctif de review = invalider les SES dont l'offset change (recalcul potentiellement de toutes les SES à chaque ajout). Vraie solution : allocation stable par système ([[renderer-builders-cleanup-todo]]).

**Why:** l'utilisateur n'était pas convaincu par l'ancien mécanisme de pointeurs ; c'est réglé, il reste ces deux suites.
**How to apply:** reproposer les restes quand on retouche le flush ou l'allocation des layouts.
