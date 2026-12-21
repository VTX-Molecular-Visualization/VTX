---
name: no-if-init-statement
description: "Pas de if avec initialisation (`if ( auto x = ...; cond )`) dans VTX"
metadata:
  node_type: memory
  type: feedback
  originSessionId: e4bd4930-f4d0-46c9-a42e-8802c8055606
  modified: 2026-12-04T17:00:29.304Z
---

Ne pas écrire de `if` avec initialisation (`if ( const T & x = f(); not x.empty() )`) : déclarer la variable sur une ligne puis tester dans le `if`.

**Why:** l'utilisateur ne veut pas de doubles instructions dans un `if` (remarque sur system_model.cpp).

**How to apply:** dans tout nouveau code VTX, sortir la déclaration avant le `if`. Ne pas réécrire de son propre chef les `if` de ce type déjà présents dans le code existant.
