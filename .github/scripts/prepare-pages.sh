#!/usr/bin/env bash
set -euo pipefail

verified_docs=$1
snapshot=$2
snapshot_ref=refs/heads/pages-snapshots

case "$GITHUB_REF" in
  refs/heads/main) version=main ;;
  refs/heads/develop) version=dev ;;
  *) echo "Unexpected Pages source ref: $GITHUB_REF" >&2; exit 1 ;;
esac

python3 docs/check-html.py "$verified_docs"
remote_snapshot=$(git ls-remote origin "$snapshot_ref")
if [[ -n "$remote_snapshot" ]]; then
  git fetch --no-tags origin "$snapshot_ref"
  git worktree add --detach "$snapshot" FETCH_HEAD
else
  git worktree add --detach "$snapshot" HEAD
  git -C "$snapshot" switch --orphan pages-snapshots
fi

if [[ -d "$snapshot/$version" ]]; then
  git -C "$snapshot" rm -qr -- "$version"
fi
mkdir "$snapshot/$version"
cp -R "$verified_docs/." "$snapshot/$version/"
printf '%s\n' "$GITHUB_SHA" > "$snapshot/$version/source-revision.txt"
# Old snapshots contain a root selector. It now belongs to the deployment copy.
git -C "$snapshot" rm -q --ignore-unmatch -- index.html
git -C "$snapshot" add -f -- "$version"
if ! git -C "$snapshot" diff --cached --quiet; then
  git -C "$snapshot" -c user.name=github-actions -c user.email=41898282+github-actions[bot]@users.noreply.github.com \
    commit -qm "docs: publish ${GITHUB_REF##*/} at $GITHUB_SHA"
fi
