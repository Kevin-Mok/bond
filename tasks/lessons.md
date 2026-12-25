# Lessons

- 2026-12-24: One checkout has one writer. Within a minute of the plan's approval, another session started step 1 in this checkout. Two writers would have overwritten each other's scaffold. Before every worker launch, run `git status --short` and list files newer than the last commit. Anything unexpected stops the launch until its owner is known.
- 2026-12-24: A remote and a push appeared in a repo whose plan says local-only. `git remote -v` and `.git/logs/refs/remotes` show it; authorship does not, because every commit carries Kevin's Git identity. Ask the owner before pushing, and check the remote before calling a checkout local-only.
