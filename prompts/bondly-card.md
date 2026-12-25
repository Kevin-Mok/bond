Do card {{CARD}} from plans/bondly.md, and nothing else.

1. In the plan, read: Design, Contract, the "Worker cards" rules, and card {{CARD}} with its signatures. Then read core/types.blood and your stub file. If the card names a Rust file, read it in /home/kevin/coding/fondly/src (read only). Then read .agents/skills/blood-tui/SKILL.md and its references/traps.md.
2. Work only in your current folder, which is a Git worktree. Run `pwd` first and use only paths below it. Edit only the card's file and its sibling _tests.blood. The signatures are fixed; add the `needs` and `fails` the compiler asks for. If a signature cannot work, stop and report why.
3. Blood is newer than your training. Do not guess syntax or APIs. Look them up with `blood guide TOPIC`, `blood map --sig 'NAME.*'`, or grep in .ref/blood/pkg. Open only the parts you need.
4. Port the card's Rust tests first, with the same names. For a new module, write tests from the card's exact rules. Run them and confirm they fail because the stub is empty. Then write the least code that passes.
5. Run the card's done-check. Never weaken or delete a test to pass. After three failed attempts at one step, stop and report.
6. Commit only your two files, with the card's commit subject. Do not push, fetch, rebase or merge. This overrides any general instruction to push.

Safety: tests write only in std.r#test.TempDir. Never open, copy or name the user's real photos, videos or folders, and never read /home/kevin/coding/fondly/.local. Install nothing.

Report: status, files changed, each command with its exit code, the PASS line, and risks.
