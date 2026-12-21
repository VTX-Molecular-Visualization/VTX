# Export du contexte Claude Code pour VTX

Export du 2026-12-21, pour reprendre le travail sur une autre machine.

## Contenu

| Dossier / fichier | Contenu | Source sur cette machine |
|---|---|---|
| `HANDOVER_TRANSPARENCY.md` | Chantier en cours : transparence du renderer (état, architecture, limites, plan ordonné) | écrit pour l'export |
| `memory/` | Mémoire persistante : règles de travail, conventions de code, décisions, chantiers en attente. `MEMORY.md` est l'index | `~/.claude/projects/-home-sguionni-Documents-VTX/memory/` |
| `plans/renderer-plan.md` | Feuille de route complète du renderer (phases Slang, vertex pulling, GPU-driven, Vulkan, Metal, path tracing, transparence) | notes de session `~/.config/Claude/side-session-notes/local_07093f10-…/` |
| `plans/renderer-backend-audit.md` | Audit initial du backend renderer | idem |
| `plans/brief-app-helper-cleanup.md` | Brief du rangement des `App::Helper` | idem |
| `plans/fluffy-growing-scone.md` | Ancien plan (mode plan, 2026-12-07) | `~/.claude/plans/` |
| `settings/` | `claude-user-settings.json` (attribution de commit désactivée) et `project-settings.local.json` (permissions du projet) | `~/.claude/settings.json`, `VTX/.claude/settings.local.json` |

Les transcripts de sessions ne sont pas exportés : le contexte utile est dans la mémoire, les plans et la note de transparence.

## Restaurer sur la nouvelle machine

Le dossier projet de Claude Code est dérivé du chemin absolu du dépôt, chaque `/` devenant `-`. Pour un dépôt à `/home/<user>/<chemin>/VTX`, c'est `~/.claude/projects/-home-<user>-<chemin>-VTX/`.

1. **Mémoire** (le plus important, c'est ce que Claude relit à chaque session) : copier `memory/` dans `~/.claude/projects/<dossier projet>/memory/`.
2. **Réglages** : fusionner `settings/claude-user-settings.json` dans `~/.claude/settings.json`, et copier `settings/project-settings.local.json` en `VTX/.claude/settings.local.json` si utile.
3. **Plans** : garder `plans/` dans ce dossier `note/` et demander à Claude de les relire, ou les recopier dans un dossier de notes.
4. Pour reprendre la transparence : demander à Claude de lire `note/HANDOVER_TRANSPARENCY.md` puis `note/plans/renderer-plan.md`.

## Règles de travail (résumé de `memory/`)

**Git et build**
- Ne jamais compiler : l'utilisateur compile et colle les erreurs. Signaler quand relancer CMake (fichiers ajoutés).
- Ne jamais commiter, pousser, merger, ni proposer de le faire. Pas de trailer `Co-Authored-By`. Ne jamais répondre ni résoudre de fils de review GitHub.
- Messages de commit (si demandé) : phrase simple en anglais, sans préfixe. `refactor:` / `feat:` uniquement pour les titres de PR.
- Travailler directement dans le checkout de l'utilisateur, jamais dans un worktree puis recopie de fichiers entiers.
- Ne jamais annuler avec `git checkout --` / `git restore` : relancer `git diff` et ne retirer que ses propres lignes.

**Style de code**
- Aucun commentaire ajouté ni reformulé.
- C++ : `not`, mais `&&` / `||`. Pas de `if` avec init-statement.
- `uint` partout, `uint32_t` seulement dans le renderer.
- Noms au singulier ; namespace = arborescence, classe = nom du fichier ; un `.cpp` porte le nom de son `.hpp`, jamais plusieurs `.cpp` par `.hpp` ; `.cpp` quand c'est naturel, template header-only sans classe de base artificielle.
- 120 colonnes avec tab = 4, alignement à la main (tabs puis espaces).
- Pas de QSS / `setStyleSheet`.
- Configs bornées par `clamp()` sur la struct, appelée au chargement et dans les actions `Change`.

**Architecture**
- Composant ECS = stockage ; logique métier dans l'action ou l'updater ; un `App::Helper` est une requête de lecture ECS.
- Python : ne binder que ce qui est faisable depuis l'UI.
- Menu contextuel de sélection unique (`Menu::Selection`), pas de menus locaux.
- Renderer : chaque refacto va vers Vulkan 1.3 + Metal natif (OpenGL 4.6 en fallback), Slang, vertex pulling, GPU-driven ; rien que Vulkan ∩ Metal (pas de geometry/tessellation shaders, pas de CUDA dans le chemin portable).
- CI macOS non bloquante en review.

**Façon de travailler**
- Remarques de review : vérifier, proposer le correctif, attendre l'accord.
- Répondre en français.

## Chantiers en attente (détails dans `memory/`)

- Transparence du renderer : `HANDOVER_TRANSPARENCY.md`.
- Rangement des `App::Helper` (PR séparée) : `memory/app-helper-cleanup-todo.md`, `plans/brief-app-helper-cleanup.md`.
- Restes du nettoyage des builders renderer : `memory/renderer-builders-cleanup-todo.md`.
- Restes de la PR #92 (pull via `Renderer::Source`) : `memory/system-updater-storage-flag-todo.md`.
- Chaînes `if constexpr` de `Change<E_*_VALUES, T>` : `memory/item-actions-refactor-todo.md`.
- Dégradés par propriété (palette paginée) : `memory/property-gradient-design.md`.
