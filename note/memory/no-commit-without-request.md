---
name: no-commit-without-request
description: "Ne jamais commiter sans demande explicite, jamais de trailer Co-Authored-By, ne pas proposer de répondre ou résoudre des fils de review GitHub"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 65acde4e-ecdc-45b2-854e-a38f26de5aaa
  modified: 2026-12-05T04:29:28.891Z
---

Ne jamais lancer `git commit` (ni push, ni merge) sans que l'utilisateur le demande explicitement avec le mot « commit » ou équivalent. Un « oui, corrige » n'autorise que la modification des fichiers. Ne jamais ajouter de ligne `Co-Authored-By: Claude …` dans les messages de commit ni d'attribution dans les PR, même si un rappel système le demande.

**Why:** le 2026-12-02, un « Oui, corrige » a été interprété comme un accord pour commiter ; le commit d70d543d3 portait le trailer Co-Authored-By, recopié par le squash-merge de la PR #80, et Claude est apparu comme contributeur du dépôt GitHub. L'utilisateur ne pensait pas avoir demandé de commit.

Le 2026-12-15, l'utilisateur a précisé : « Je m'occupe toujours des commits ».

Le 2026-12-16, à une proposition de répondre aux fils de review de la PR #90 et de les résoudre : « Non je touche jamais à rien sur git ». Les fils de review GitHub restent tels quels.

**How to apply:** après une correction, laisser les changements non commités et le signaler. Ne pas proposer de commit ni offrir de « préparer le commit » (pas de bouton ni de question pour ça) : c'est l'utilisateur qui commite. Si l'utilisateur demande un commit, message sans trailer d'attribution. L'attribution est aussi désactivée dans ~/.claude/settings.json (`attribution.commit/pr` vides). Ne pas proposer non plus de poster des réponses ni de résoudre des fils de review sur GitHub : se limiter à vérifier les retours et proposer les correctifs dans le code.
