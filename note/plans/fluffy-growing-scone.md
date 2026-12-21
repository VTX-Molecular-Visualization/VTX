# Coloration par propriété — phase 2 : App, UI, Python

## Contexte

La phase 1 (renderer) est faite : palette paginée `uint16`, 33 pages Crameri (`E_GRADIENT`, 21 séquentielles `BATLOW..TOKYO` puis 12 divergentes `BROC..STON`), et `_applyPropertyColors` dans `system_build.hpp`, qui calcule les index à partir de `Cache::System::Data::propertyColorAtoms` (`PropertyColor { property, scope, gradient } → IndexRangeList`) et `properties` (`Core::Struct::Property`). Côté App, rien n'est encore branché : les deux pointeurs du cache valent `nullptr`.

Objectif : un color scheme `PROPERTY` **exclusif** comme les autres, sur le modèle de `CUSTOM` (scheme + paramètre). L'App ne stocke que propriété, scope, gradient et plages ; le renderer calcule les index au moment de l'upload. Pas de variante structure secondaire. Pas de min/max utilisateur pour l'instant.

Décisions :
- **Accessibilité : débranchée pour les dégradés.** On n'appelle pas `setGradientLayouts`, les pages restent les tables d'origine dans tous les modes. Le choix des pages à transformer sera fait plus tard.
- Multi-système : les systèmes sélectionnés **qui n'ont pas la propriété sont ignorés** et gardent leurs couleurs (choix par défaut, à confirmer).
- Python : **méthode dédiée** `setPropertyColorScheme( property, gradient, scope )` (choix par défaut, à confirmer).

## 1. Renderer (petits ajouts)

`lib/renderer/include/public/renderer/color.hpp` :
- `E_COLOR_SCHEME::PROPERTY` ajouté à l'enum (après `CARBON_CUSTOM`). Il n'apparaît jamais comme clé de `colorSchemeAtoms` ; le `else assert` de `buildAtomColors` reste valide.
- `constexpr E_GRADIENT FIRST_DIVERGING_GRADIENT = E_GRADIENT::BROC;` pour séparer séquentielles et divergentes dans le menu.
- `std::string_view getGradientName( E_GRADIENT )`, déclarée ici et générée dans `color_gradient.cpp` avec les noms Crameri (`batlow`, `batlowW`, `grayC`…). Mettre à jour le script de génération en conséquence.
- Le commentaire `@brief Gradient layout structure.` au-dessus de `PropertyColor` est obsolète : je te le signale, je n'y touche pas.

## 2. Modèle App

`lib/app/include/app/system/color.hpp` : ajouter
`std::unordered_map<Renderer::Color::PropertyColor, Core::Struct::IndexRangeList> propertyColorAtoms;`

## 3. Actions `lib/app/include/app/action/color.hpp`

- `Add<ITEM>` : nouvelle surcharge `execute( Entity, const Renderer::Color::PropertyColor &, const IndexRangeList & = {} )`.
- Factoriser le cœur dans une fonction privée qui, pour un ensemble d'atomes, **les retire de toutes les maps** (`colorSchemeAtoms`, `customColorAtoms`, `carbonCustomColorAtoms`, `propertyColorAtoms`) puis **les fusionne dans la map cible**. Les trois cas (scheme, custom/carbon custom, propriété) l'utilisent ; ça supprime la duplication des deux branches actuelles et garantit l'exclusivité dans les deux sens. Les plages vides restantes peuvent rester (comportement actuel).
- `assert( scope == ATOM || scope == RESIDUE )` sur la `PropertyColor`.
- `AddItem` : même surcharge avec `E_SYSTEM_ITEM`.
- `AddSelected` : surcharge `execute( const PropertyColor & )` qui saute les systèmes sans la propriété (`Helper::Property::hasProperty`).

## 4. Helpers

`lib/app/src/app/helper/system.cpp` (+ `.hpp`) :
- `countAssignedColorAtoms` : compter `propertyColorAtoms`.
- `getColorScheme` : renvoyer `PROPERTY` si une plage de `propertyColorAtoms` contient l'élément.
- Nouveau `getPropertyColor( SystemItemView ) -> std::optional<PropertyColor>` pour les coches du menu.
- `isColorSchemeRoot` : boucle sur `propertyColorAtoms` comme pour les autres maps.

`lib/app/src/app/helper/property.cpp` (+ `.hpp`) : nouveau `getNumericNames( Entity, E_SYSTEM_ITEM ) -> std::vector<std::string>` (noms triés des propriétés `int64`/`double` du scope).

## 5. Câblage `lib/app/src/app/pass/system_updater.cpp` (+ `.hpp`)

- `_getSystemData` : ajouter en fin d'init positionnelle `&color.propertyColorAtoms` et `REG().try_get<Core::Struct::Property>( p_entity )`.
- `on_construct<Core::Struct::Property>` : le composant est émplacé après l'ajout du système, et l'emplacement peut déplacer le stockage EnTT des autres systèmes. Lever un flag qui force, dans `update()`, le même `patchSystem` de tous les systèmes que pour `systemChanged`.
- `on_update<Core::Struct::Property>` : si le système est enregistré et que `propertyColorAtoms` n'est pas vide, `RENDERER().setSystemDirty( handle, E_SYSTEM_DIRTY::COLOR )`.
- Membres `ScopedConnection` + handlers `_onConstructProperty` / `_onUpdateProperty` sur le modèle des handlers existants.

## 6. UI

`lib/ui/qt/include/ui/qt/menu/color_scheme.hpp` :
- `Selected` gagne `std::optional<Renderer::Color::PropertyColor> property`.
- Constructeur : paramètre supplémentaire `std::vector<std::pair<std::string, E_SYSTEM_ITEM>>` des propriétés numériques (vide par défaut → pas de sous-menu), plus la `PropertyColor` courante optionnelle pour la coche.
- Sous-menu **Property** : une entrée par propriété (« nom (atom) » / « nom (residue) »), chacune ouvrant deux sections *Sequential* / *Diverging* avec un `QWidgetAction` par gradient.
- Nouveau widget privé `GradientItem` à côté de `ColorItem` : `paintEvent` peint les 256 couleurs de `getGradientColors` en bandes verticales (via `Helper::toQColor`) et le nom `getGradientName` à gauche. Pas de QSS.

`lib/ui/qt/src/ui/qt/menu/selection.cpp` :
- Construire la liste des propriétés numériques (union sur les systèmes ayant une sélection non vide, avec `getNumericNames` pour ATOM et RESIDUE) et la passer au menu.
- `colorSchemeParams` : si `property`, ajouter `PARAM_PROPERTY` (string), `PARAM_PROPERTY_SCOPE` (int), `PARAM_GRADIENT` (int) — nouvelles clés dans `ui/qt/include/ui/qt/actions.hpp`.

`lib/ui/qt/src/ui/qt/actions.cpp` (`SET_COLOR_SCHEME`) : si le scheme vaut `PROPERTY`, reconstruire la `PropertyColor` et exécuter `AddSelected( propertyColor )`.

`lib/ui/qt/src/ui/qt/widget/tree/system.cpp` (pastille du tree) : passer les propriétés numériques de `_system` et la `PropertyColor` courante (`getPropertyColor`) ; sur sélection d'une propriété, `AddItem( _system, item, propertyColor, index )`.

## 7. Python

- `python_binding/color.cpp` : `declareEnum<Renderer::E_GRADIENT>( module, "GRADIENT", … )` (le `COUNT` est déjà ignoré par `declareEnum`).
- `python_binding/topology/actions.hpp` : `setPropertyColorScheme( Target, property, gradient, scope )` → `AddItem`, et ajout dans `bindStyle`.
- `python_binding/selection.cpp` : `SelectionView::setPropertyColorScheme` → `AddSelected`.
- `script/python_api_doc.py` : ajouter `GRADIENT` dans les deux listes en dur.
- `app/test/data/python_binding_smoke.py` : un appel avec une propriété importée.

## 8. Tests

`lib/app/test/color.cpp` (nouveau, sur le modèle de `test/visibility.cpp` : `App::Fixture`, `loadSystem()`, 1AGA) :
- `Action::Property::Set` d'une propriété `double` sur les atomes ;
- `AddItem` propriété sur le système → `propertyColorAtoms` couvre tous les atomes, les autres maps sont vides, `countAssignedColorAtoms == atomCount`, `getColorScheme == PROPERTY`, `getPropertyColor` renvoie la clé ;
- `AddItem( ATOM )` sur un résidu → les atomes de ce résidu quittent `propertyColorAtoms`, le compte reste juste ;
- `getNumericNames` ignore une propriété `string`.

## Vérification

Tu compiles toi-même (relancer CMake si un fichier est ajouté).
1. Tests `app` (nouveau `color.cpp`, `python_api` avec le smoke test), tests `renderer`.
2. Dans l'app : importer un JSON de propriétés (B-factor ou score par résidu), sélectionner, *Color scheme → Property → nom → batlow* : dégradé visible en sphères, sticks, SES ; recolorer une partie en *Atom* puis revenir ; modifier une valeur dans l'inspecteur → couleur mise à jour.
3. Sélection sur deux systèmes dont un sans la propriété → le second garde ses couleurs.
4. Pastille du tree : coche sur la bonne propriété et le bon gradient.
5. Modes d'accessibilité : le layout change, les dégradés non.
