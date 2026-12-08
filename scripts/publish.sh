#!/usr/bin/env bash
set -euo pipefail

REMOTE="${NIIX_REMOTE:-https://github.com/techniixdotcom/niix-torrent.git}"
BRANCH="${NIIX_BRANCH:-main}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(head -n1 "$ROOT/VERSION" | tr -d '[:space:]')"
MESSAGE="${1:-NiiX Torrent $VERSION}"

cd "$ROOT"

export GIT_PAGER=cat PAGER=cat

if ! command -v git >/dev/null 2>&1; then
    source "$ROOT/scripts/prereqs.sh"
    echo "git is not installed - installing it"
    _install_packages native
fi

if [ -z "$(git config user.name || true)" ] || [ -z "$(git config user.email || true)" ]; then
    echo "error: git does not know your name and e-mail yet. Set them once with:" >&2
    echo "         git config --global user.name  \"Your Name\"" >&2
    echo "         git config --global user.email \"you@example.com\"" >&2
    exit 1
fi

if [ ! -d .git ]; then
    echo "[git] connecting this folder to $REMOTE"
    git init --quiet --initial-branch="$BRANCH"
    git remote add origin "$REMOTE"

    if git fetch --quiet origin "$BRANCH" 2>/dev/null; then
        git reset --quiet --mixed FETCH_HEAD
        git branch --quiet --set-upstream-to="origin/$BRANCH" "$BRANCH" 2>/dev/null || true
        echo "[git] continuing from the existing history on GitHub"
    else
        echo "[git] the repository has no '$BRANCH' branch yet - this will be its first commit"
    fi
else
    if git remote get-url origin >/dev/null 2>&1; then
        git remote set-url origin "$REMOTE"
    else
        git remote add origin "$REMOTE"
    fi

    current="$(git rev-parse --abbrev-ref HEAD)"
    if [ "$current" != "$BRANCH" ]; then
        echo "error: you are on branch '$current' but publishing '$BRANCH'." >&2
        echo "       Switch with 'git switch $BRANCH' or run:  NIIX_BRANCH=$current scripts/publish.sh" >&2
        exit 1
    fi
fi

git add --all

git update-index --chmod=+x build.sh scripts/bootstrap.sh scripts/prereqs.sh scripts/publish.sh

if git diff --cached --quiet; then
    echo "[git] no changes to commit"
else
    echo "[git] changes in this upload:"
    git diff --cached --shortstat
    git commit --quiet -m "$MESSAGE"
    echo "[git] committed: $MESSAGE"
fi

echo "[git] pushing to $REMOTE ($BRANCH)"
if ! git push --set-upstream origin "$BRANCH"; then
    echo >&2
    echo "error: the push was rejected. If GitHub has commits you do not have here, run" >&2
    echo "         git pull --rebase origin $BRANCH" >&2
    echo "       and then this script again. If it is a sign-in problem, check that your" >&2
    echo "       account may write to the repository." >&2
    exit 1
fi

WEB="${REMOTE%.git}"
WEB="${WEB/#git@github.com:/https://github.com/}"

echo
echo "Done: $WEB"
echo "Create the release at: $WEB/releases/new"
