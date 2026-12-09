#!/usr/bin/env bash
# Fail loudly when a fix has moved something important outside the repository,
# or when a build starts depending on paths that will not survive a reboot.
set -u

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root" || exit 2
fail=0

say() { printf '%s\n' "$*"; }
bad() { printf 'FAIL: %s\n' "$*"; fail=1; }

# 1. Build scripts must not read or write /tmp.
hits=$(grep -rn --include='*.sh' --include='*.py' -e '/tmp/' scripts measurements/ufs-screen-only/ufs-usb-cdc/ufs-nop-usb/device/scripts 2>/dev/null | grep -v '^scripts/check-invariants.sh' || true)
[ -n "$hits" ] && bad "build code references /tmp:"$'\n'"$hits"

# 2. Source that the build reads must be tracked (generated files are allowed to be untracked).
untracked=$(git -C UniXNU status --porcelain 2>/dev/null | awk '{print $2}' \
  | grep -E '\.(patch|py|sh|c|cc|cpp|h|hpp|mm|rs|toml|json)$' | grep -v '^package/Build/' || true)
[ -n "$untracked" ] && bad "UniXNU has untracked/uncommitted source:"$'\n'"$untracked"

# 3. Inputs the build needs must exist and be listed.
list=.cache/inputs/inputs.json
if [ -f "$list" ]; then
  while read -r rel; do
    [ -e ".cache/inputs/$rel" ] || bad "missing input: .cache/inputs/$rel"
  done < <(python3 -c 'import json,sys;d=json.load(open(sys.argv[1]));print("\n".join(d.get("inputs",{}).keys()))' "$list" 2>/dev/null)
else
  say "WARN: .cache/inputs/inputs.json absent; input list not enforced"
fi

# 4. Submodule pins must be reachable from a remote.
for m in UniXNU UniXNU/drivers/GopFramebuffer UniXNU/drivers/AdrenoMetal; do
  [ -e "$m/.git" ] || continue
  sha=$(git -C "$m" rev-parse HEAD 2>/dev/null) || continue
  url=$(git -C "$m" config --get remote.origin.url 2>/dev/null || true)
  if [ -z "$url" ]; then
    bad "$m HEAD $sha has no origin remote"
  elif ! git -C "$m" ls-remote --heads "$url" 2>/dev/null | grep -q "^$sha"; then
    bad "$m HEAD $sha is not on any remote branch of $url"
  fi
done

[ "$fail" = 0 ] && say "OK: invariants hold"
exit "$fail"
