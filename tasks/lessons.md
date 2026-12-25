# Lessons

- 2026-12-24: One checkout has one writer. Within a minute of the plan's approval, another session started step 1 in this checkout. Two writers would have overwritten each other's scaffold. Before every worker launch, run `git status --short` and list files newer than the last commit. Anything unexpected stops the launch until its owner is known.
