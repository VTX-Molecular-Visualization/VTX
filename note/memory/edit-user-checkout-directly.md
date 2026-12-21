---
name: edit-user-checkout-directly
description: "Edit directly in the user's checkout (/home/sguionni/Documents/VTX), never in an isolated worktree, never copy whole files over theirs"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 8cd5206e-9f5a-49be-85fc-b5344266b919
  modified: 2026-12-14T07:51:59.754Z
---

Work directly in the user's files in `/home/sguionni/Documents/VTX`, on the branch they have checked out. Do not work in a `.claude/worktrees/...` worktree and then copy files over theirs. On 2026-12-14, copying whole files with `cp` overwrote changes the user was making to the same files in parallel.

**Why:** the user reviews and edits in their own checkout (CLion) while I work. A whole-file copy silently wipes out their edits.

**How to apply:** if the session starts in a worktree, ask for access to the main checkout (request_directory) and use Edit on the files after reading them. Never apply changes with `cp` or by overwriting a whole file. Make targeted edits on the current content.
