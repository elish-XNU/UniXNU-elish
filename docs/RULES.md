# Working rules

These exist because things have been lost before. They are not advice; a change
that breaks one of them is not done.

1. **Nothing important lives outside the repository.**
   Source goes in git. Inputs that cannot be rebuilt go under `.cache/inputs/`
   and are listed in `.cache/inputs/inputs.json`. `/tmp` holds one-shot files
   only.

2. **No deletion without an inventory.**
   Before removing a build directory, an input, or an archive, write down what is
   inside, its sha256, and how it is regenerated. Anything without a regeneration
   command is kept.

3. **Every claim states its evidence.**
   A status line in the docs must point to a log path, a commit sha, or a
   `file:line`. Unverified statements are labelled unverified. "It probably..."
   does not enter a README.

4. **Fixes are verified by a build from a clean clone.**
   A change counts as fixed only when `git clone --recurse-submodules` plus the
   documented command produces the image that was tested. Local-only files that
   the build needs make the fix invalid.

5. **One variable per experiment.**
   Each boot changes exactly one thing, and the log excerpt that shows the
   effect is recorded next to the image sha.

6. **History is read before hypotheses are made.**
   Before any "this never worked" or "this regressed" reasoning, search the
   session database (`~/.config/openchamber/message-search.sqlite`) and the
   commit log for prior working states.

7. **Run the invariant check before every push.**
   `scripts/check-invariants.sh` must pass. It catches `/tmp` references,
   uncommitted source, missing inputs, and submodule pins that no remote has.

8. **Device work needs no human present.**
   Boots, captures and reboots go through software (`fastboot -s <serial>`,
   `xnu_usb_control.py`, CDC capture). If a step truly needs a key press, stop
   and report instead of asking.
