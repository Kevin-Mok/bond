# UI patches

One file per change to a package that `scripts/vendor` copies into `pkg/`, named
`pkg-ui-<change>.patch`. Paths inside the patch start with `pkg/ui/`.

`scripts/vendor` applies every `*.patch` here with `git apply` after copying, and skips one that is
already applied. A patch that no longer applies stops the copy with an error.

Each patch carries its own check, run under `xvfb-run`, in the card that adds it.
