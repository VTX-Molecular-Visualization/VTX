# VTX : chantiers en attente et idées

Regroupé le 2026-12-28 à partir de la mémoire de Claude, après comparaison avec le code de `feat/renderer-transparency` (`75bd106fc`). Vérifier l'état du code avant de reprendre un point, et retirer d'ici ce qui est terminé.

## Documents séparés

- Transparence du renderer : `note/HANDOVER_TRANSPARENCY.md`. Le commit wip `46a9ec613` qu'il décrit a été annulé le 2026-12-21 par `75bd106fc`.
- Feuille de route du renderer (Slang, vertex pulling, GPU-driven, Vulkan, Metal, path tracing) et suites du nettoyage des builders : `note/plans/renderer-plan.md`, avec l'audit dans `note/plans/renderer-backend-audit.md`.
- Rangement des `App::Helper` : `note/plans/brief-app-helper-cleanup.md`. La destination de chaque groupe de fonctions reste à décider avec l'utilisateur.

## Chantiers à reprendre

### `Renderer::Source` : suites de la PR #92

L'ancien mécanisme de pointeurs vers les composants EnTT est remplacé par un pull via `Renderer::Source::System` / `::Mesh`, implémentés par `SystemUpdater` et `MeshUpdater`. À reproposer quand on retouche le flush ou l'allocation des layouts :

- **Sources stockées** : `setSystemSource` / `setMeshSource` font garder au renderer des pointeurs vers les updaters. Piste recommandée : passer les sources à `render( … )` ou au flush, sans pointeur stocké. Refusé pour la #92, pour en limiter la portée.
- **Ordre des systèmes** : `_impl->systems` est un `unordered_map`, donc un ajout peut réordonner les offsets d'atomes. Le correctif actuel invalide les SES dont l'offset change, ce qui peut toutes les recalculer. Vraie solution : une allocation stable par système (voir les prérequis sur les ranges dans `renderer-plan.md`).

### Actions `Change` : chaînes `if constexpr` (suite de la PR #82)

Remplacer les chaînes `if constexpr` de `Change<E_*_VALUES, T>` dans `action/graphics_config.hpp`, `action/representation.hpp` et `action/material.hpp`. Chantier à part.

Décisions de la #82 à respecter :
- Les constructeurs de `RangeList` restent `explicit` : une conversion implicite `Index` → `RangeList` laisserait passer `bool` et `ColorIndex` en silence. Pas de surcharge de confort `Index`.
- Item non géré (BOND) : les mappers et les requêtes (`getVisibleState`…) lèvent `std::invalid_argument`. C'est volontaire.

### Dégradés par propriété : suites

En place (PR #81) : palette paginée `uint16` (page × 256 + entrée), pages de colormaps préremplies, scheme exclusif `PROPERTY`, échelle linéaire ou logarithmique, min/max automatiques sur les plages.

Prévu plus tard :
- min/max réglables par l'utilisateur ;
- seuils exacts (type pLDDT), avec un éditeur de seuils.

Solutions écartées, à ne pas reproposer sans élément nouveau :
- RGBA par atome : le layout indexé existe pour économiser la VRAM ;
- propriétés envoyées au GPU ;
- bits de flag comme sélecteur de page : couplage entre couleur et flags ;
- mélange GLSL a/b/t : même précision effective, et consomme des entrées de palette.

### Callbacks vers `entt::delegate`

Passer les callbacks non propriétaires de `std::function` à `entt::delegate` (`Util::EventHub::Delegate`), par cohérence avec EnTT :
- `Renderer::onReady` ;
- callbacks par défaut de `ThreadManager` (progress / terminated) ;
- `LOGGER::setCallback`.

Les réveils (`setOnPending`, `setFrameScheduler`) utilisent maintenant `Util::AtomicCallback` : à réexaminer seulement dans ce cadre. Les callbacks propriétaires restent en `std::function` : `BaseThread::AsyncOp` / `EndCallback`, `CallbackHttpGet`, `ActionHandler` de Qt.

`entt::delegate` ne sait pas encoder `noexcept` : garder la garantie à la compilation avec un setter template `setX<auto Candidate>( Type & )` et un `static_assert` sur `std::is_nothrow_invocable_v`, sans exposer de setter prenant un delegate brut.

### Export `WriteSelection` / `WriteVisible`

`App::Action::IO::WriteSelection` et `WriteVisible` sont le travail en cours d'un collègue. Ne pas les binder en Python tant que l'utilisateur ne les a pas validées avec lui.

## Idées pour plus tard

- **Mêmes warnings sur MSVC et GCC** : les warnings sont maintenant des erreurs sur les deux (`COMPILE_WARNING_AS_ERROR`), mais GCC n'a toujours pas `-Wconversion`, donc un `size_t` → `int` (C4267) ne casse que la CI Windows. Commencer par compter les warnings avec `-Wconversion` sans `-Wsign-conversion`, et isoler les headers tiers. Alternative : clang-tidy `bugprone-narrowing-conversions`.
- **Tracy** : si on veut des temps par étape, l'ajouter via Conan derrière une option désactivée par défaut, avec `ZoneScopedN` dans `Pipeline::_step` et `FrameMark` à la fin de `VTXApp::update()`. Patch séparé, car il touche Conan et CMake. L'ancien `Util::Monitoring` a été supprimé : sa moyenne n'avait plus de sens avec une boucle qui dort.
- **AOP en C++** : chercher des techniques natives pour brancher un comportement transversal sans modifier les classes (réflexion C++26, etc.). AspectC++ est écarté car il réécrit les sources. Mixins, policies et wrappers ne conviennent pas quand la notification part de l'intérieur de la classe, comme dans les workers de `ThreadManager`.

## Décisions prises, à ne pas remettre en cause sans raison

- **Boucle principale à la demande** : les frames ne tournent que si `App::PENDING_UPDATES()` est non nul ; rien ne doit tourner en permanence au repos. Ne pas réintroduire de `QTimer( 0 )`.
- **VSync** : le changement s'applique au prochain démarrage, car Qt réapplique le `swapInterval` de la fenêtre native à chaque `makeCurrent`. L'autre solution était de recréer la fenêtre native et le contexte GL (environ 110 à 160 lignes), ce qui permettrait aussi de récupérer une perte de contexte.
- **Entrées utilisateur** : `Widget::Renderer` (nom conservé) gère clavier, souris et `KB_LAYOUT`. `Widget::OpenGLRenderer` ne porte que la surface et le contexte GL, pour que d'autres backends puissent s'y substituer.
