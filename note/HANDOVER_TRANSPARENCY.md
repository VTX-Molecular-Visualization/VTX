# Transparence du renderer : note de reprise

Branche `feat/renderer-transparency` (base `dev`). État au 2026-12-21.

## Commits de la branche

| Commit | Contenu |
|---|---|
| `a3a43fe64` Add opacity slider for each representation primitive | `sphereOpacity`, `cylinderOpacity`, `ribbonOpacity`, `sesOpacity` dans `Renderer::Representation` (bornés par `clamp()`), upload `RepresentationAttribute`, `representation.slang`, action `Change`, sérialisation, Python, presets, sliders UI. Dans `buildCache`, une SES opaque (`sesOpacity >= OPACITY_MAX`) masque les autres primitives du preset ; une SES transparente ne masque plus rien. |
| `d82de490f` Add blend mode in render graph | `E_SETTING::BLEND_ADDITIVE`, `Desc::Pass::clearColor` + `PassBuilder::clearColor()`, blend `ONE, ONE` dans l'executor GL. La sphère de jonction suit `cylinderOpacity` quand le preset a des cylindres sans sphères. |
| `46a9ec613` transparency pass wip | Tout le reste, décrit ci-dessous. |

## Ce qui est testé

- SES transparente en WBOIT simple : **fonctionne** (testé par l'utilisateur).
- Constaté : saut visuel brutal entre 1,0 et 0,99. Corrigé par la « couche avant exacte » (option A, ci-dessous), **pas encore testé**.
- Sphères, cylindres et rubans transparents : codés, **pas encore compilés ni testés**.

## Architecture en place

### Méthode : couche avant exacte + WBOIT pour le reste

Ordre des passes : `Geometric` → `LinearizeDepth` → SSAO → `Shading` → **`TransparencyFront`** → **`Transparency`** → **`TransparencyComposite`** → aberration chromatique, pixelize, outline, sélection, CRT, tone mapping, FXAA.

1. **`TransparencyFront`** (pré-passe) : dessine les primitives transparentes avec test de profondeur dans son propre depth buffer (`TransparencyFrontDepth`, `DEPTH_COMPONENT32F`) et écrit la distance de la couche transparente la plus proche dans `TransparencyFrontDistance` (R32F). Rejette ce qui est derrière l'opaque en lisant `Depth`.
2. **`Transparency`** : blend additif, clear à 0, pas d'attachement de profondeur.
   - Fragment à la distance de la couche avant (tolérance relative `FRONT_LAYER_TOLERANCE = 1e-4`) → `TransparencyFrontColor` (RGBA16F) reçoit (c·α, α).
   - Autres fragments → WBOIT : `TransparencyAccumulation` (RGBA16F) reçoit (c·α·w, α·w), `TransparencyAbsorbance` (R16F) reçoit −ln(1−α).
   - Poids : w = α · clamp(3000 · (1 − z_ndc)³, 0,01, 3000), avec `computeDepth` du module `impostor`.
3. **`TransparencyComposite`** : T = e^(−A), arrière = lerp(moyenne, opaque, T), résultat = front.rgb + (1 − α_front) · arrière. α_front plafonné à 1 (jointures entre patchs).

Pourquoi trois passes : la pré-passe a besoin de la profondeur opaque définitive, et la passe transparente du minimum final de la pré-passe. MBOIT et Wavelet Transparency en demandent aussi trois.

### Pas de listes de draws séparées

Chaque primitive est dessinée dans les trois passes avec les mêmes géométries et buffers indirects. Le vertex shader rejette ce qui n'est pas dans la passe (`isInPass( opacity, p_transparentPass )` → `CULLED_POSITION`, dans `representation.slang`).

### Shaders

- Chaque shader de primitive (`sphere`, `cylinder`, `ribbon`, `ses/sesdf/*_patch`) a :
  - `primitiveVertex` / `patchVertex( …, p_transparentPass )`, avec deux entrées `vertexMain` et `vertexTransparent` ;
  - l'intersection extraite (`intersectSphere`, `intersectCylinder` + `CylinderHit`, `intersectPatch`, `ribbonNormal`) ;
  - trois fragment shaders : `fragmentMain` (G-buffer), `fragmentTransparent`, `fragmentFront` ;
  - `nointerpolation float opacity` dans `VertexOutput`.
- `transparency.slang` : textures `depth` et `frontDepth`, `isBehindOpaque`, `frontOutput`, `transparentOutput` (éclairage + brouillard + répartition avant/WBOIT). `FrontOutput` écrit en `SV_Depth` (le cylindre l'exige), ce qui coupe l'early-z de la pré-passe.
- `transparency_composite.slang` : composition plein écran.

### Éclairage partagé

- `shading/config.slang` : `ConstantBuffer<ShadingConfig> shading` (anciens uniforms de la passe Shading + `lightingMode`) et `computeFogFactor`.
- Côté C++ : buffer global `ShadingConfig` (paramètre `shading`) déclaré dans `PostProcess::Shading::build`, rempli par `upload()` (qui écrit aussi le mode en dernier).
- `shading/lighting.slang` : `ILighting`, `DiffuseLighting`, `GlossyLighting`, `ToonLighting`, `FlatLighting`, et `computeLighting` qui choisit selon `shading.lightingMode`. En PBR, retombe sur le diffus.

### Choix des entry points (nécessaire pour avoir plusieurs variantes dans un même `.slang`)

- `Desc::Program::entryPoints` + `ProgramBuilder::entryPoints( { … } )` → `SlangCompiler::compile( path, target, entryPoints )` (`findEntryPointByName`).
- Quand une liste est donnée, la réflexion **ne garde que les paramètres utilisés** par ces entry points (`getEntryPointMetadata` + `isParameterLocationUsed`) ; sinon le programme opaque verrait la texture `depth` de la variante transparente et le binding échouerait. Sans liste : comportement inchangé.
- Les programmes `Sphere`, `Cylinder`, `Ribbon` et `SES.*` de `Geometric` déclarent `{ "vertexMain", "fragmentMain" }`.
- Les programmes transparents sont décrits par la table `PRIMITIVES` de `builder/transparency.hpp`, ajoutés par `_addPrimitives`, et nommés `TransparencyFront.<Primitive>` / `Transparency.<Primitive>`.

### Contraintes découvertes

- La réflexion Slang liste tous les paramètres globaux des modules importés, même inutilisés.
- Un paramètre texture doit être une entrée de la passe, sinon `resolveProgramParameters` lève une exception.
- Les buffers sont résolus globalement par nom de paramètre.
- Le cache GL des programmes est indexé par `program.name` seulement : chaque variante doit avoir un nom unique.

## Limites connues

- Pas de SSAO, d'outline ni de sélection sur les surfaces transparentes (elles ne sont pas dans le G-buffer). Les objets opaques derrière gardent ces effets, dessinés par-dessus la surface.
- Pas de picking des objets transparents : le clic atteint ce qui est derrière.
- En PBR, éclairage diffus sans IBL ni matériau.
- WBOIT : les couches derrière la couche avant sont moyennées.
- Coût : vertex shader de toutes les primitives exécuté trois fois, passes transparentes toujours présentes même sans objet transparent.
- Cylindres transparents : zone plus opaque aux jonctions avec les sphères (deux couches).

## Plan pour la suite (ordre proposé)

1. **Tester** la couche avant exacte (transition 1,0 → 0,99) et les sphères, cylindres, rubans transparents. Si une erreur de binding `depth` / `frontDepth` apparaît, c'est le filtrage par entry point de `slang_compiler.cpp` (risque sur la cible GLSL).
2. **Deux structs de sortie pour la pré-passe** (proposé, pas encore validé) : `SV_DepthGreaterEqual` pour sphère, SES et ruban, `SV_Depth` pour le cylindre seul, pour rendre l'early-z aux premiers.
3. **Pré-passe enrichie** : écrire aussi normale, flag de sélection et id de la couche avant ; Outline et Sélection la lisent (bord sur min(profondeur opaque, profondeur transparente)), puis picking. La SES devra être pickable plus tard (demande de l'utilisateur).
4. **PBR transparent** : sortir `sampleMaterial`, triplanaire, `computePBR`, `computeEnvironmentLighting` dans un module, les appeler dans `transparentOutput` en mode PBR, ajouter cubemap et textures matériau en entrée de la passe `Transparency`. Option : opacité modulée par Fresnel.
5. **Performance** :
   - sauter les passes transparentes quand aucune représentation n'est transparente (flag CPU) ;
   - profondeur opaque en lecture seule (nouveau réglage type `E_SETTING::DEPTH_READ_ONLY`, `glDepthMask( GL_FALSE )`) pour un vrai early-z dans `Transparency` (remplace `isBehindOpaque`), et initialisation du depth buffer de la pré-passe depuis `DepthRaw` ;
   - à terme (phase 5 GPU-driven) : listes de draws opaque / transparente produites par la compaction, grâce à l'index de représentation des draw records.
6. **Imposteur du cylindre conservatif** (chantier à part) : sommets déplacés vers la caméra le long de leur rayon de vue, pour passer en `SV_DepthGreaterEqual` partout, passe opaque comprise.
7. **Si plusieurs couches transparentes rendent mal** : MBOIT ou Wavelet Transparency, sur la même infrastructure.
8. SSAO sur les surfaces transparentes : accepté comme limite pour l'instant.

Côté App (idée de l'utilisateur, non décidée) : à terme, une opacité découplée des représentations, sous forme de color scheme / listes de plages avec une opacité donnée. Pour l'instant : opacité par primitive de la représentation.
