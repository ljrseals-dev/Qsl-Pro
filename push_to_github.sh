#!/usr/bin/env bash
# Adds qsl-kernel/ to ljrseals-dev/game-engine-files on a new branch. Needs git and gh (gh auth login).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo=ljrseals-dev/game-engine-files
work="$(mktemp -d)"
gh repo view "$repo" >/dev/null 2>&1 || gh repo create "$repo" --private --add-readme
gh repo clone "$repo" "$work/r"
cd "$work/r"
git checkout -b add-qsl-kernel
if [ -e qsl-kernel ]; then echo "qsl-kernel/ already exists, stopping"; exit 1; fi
cp -r "$here/qsl-kernel" .
mkdir -p .github/workflows
mv qsl-kernel/.github/workflows/qsl-kernel.yml .github/workflows/
rm -rf qsl-kernel/.github
git add qsl-kernel .github/workflows/qsl-kernel.yml
git commit -m "Add QSL kernel module"
git push -u origin add-qsl-kernel
gh pr create --fill
