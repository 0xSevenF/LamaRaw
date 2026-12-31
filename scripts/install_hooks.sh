#!/usr/bin/env bash
# Install the LamaRaw pre-push privacy hook in the current Git repository.
set -eu

die() { printf 'install_hooks: %s\n' "$*" >&2; exit 1; }

case ${1:-} in
  -h|--help)
    printf 'Usage: bash scripts/install_hooks.sh\nInstalls a pre-push hook that runs scripts/privacy_check.sh.\n'
    exit 0;;
  '') ;;
  *) die "unknown option";;
esac

ROOT=$(git rev-parse --show-toplevel 2>/dev/null) || die "run inside a Git working tree"
cd "$ROOT"
[ -f scripts/privacy_check.sh ] || die "scripts/privacy_check.sh is missing"

HOOK=$(git rev-parse --git-path hooks/pre-push)
case $HOOK in
  /*|[A-Za-z]:[\\/]*) ;;
  *) HOOK="$ROOT/$HOOK";;
esac
HOOKDIR=$(dirname -- "$HOOK")

CONFIGURED=$(git config --get core.hooksPath || true)
if [ -n "$CONFIGURED" ]; then
  DEFAULT=$(git rev-parse --git-common-dir)
  case $DEFAULT in /*|[A-Za-z]:*) ;; *) DEFAULT="$ROOT/$DEFAULT";; esac
  if [ "$HOOKDIR" != "$DEFAULT/hooks" ]; then
    die "core.hooksPath is set; integrate scripts/privacy_check.sh --pre-push into that directory manually"
  fi
fi

MARKER='# LamaRaw privacy pre-push hook'
if [ -L "$HOOK" ]; then
  die "an existing pre-push hook is a symbolic link; it was not changed"
fi
if [ -e "$HOOK" ]; then
  if ! grep -F -q "$MARKER" "$HOOK"; then
    die "an existing pre-push hook was not changed; integrate scripts/privacy_check.sh --pre-push into it"
  fi
fi

mkdir -p "$HOOKDIR"
TMPHOOK=$(mktemp "$HOOKDIR/.lamaraw-pre-push.XXXXXXXXXX")
cleanup() { rm -f -- "$TMPHOOK"; }
trap cleanup EXIT

cat > "$TMPHOOK" <<'HOOK_END'
#!/usr/bin/env bash
# LamaRaw privacy pre-push hook
set -eu
ROOT=$(git rev-parse --show-toplevel) || exit 2
# Git for Windows returns a drive-letter path, which Bash can treat as relative
# when it launches another script from a Git hook.
if command -v cygpath >/dev/null 2>&1; then
  ROOT=$(cygpath -u -- "$ROOT") || exit 2
fi
CHECKER="$ROOT/scripts/privacy_check.sh"
if [ ! -f "$CHECKER" ]; then
  printf 'pre-push: scripts/privacy_check.sh is missing; push blocked.\n' >&2
  exit 2
fi
# Use the Bash running this hook; on Windows, PATH may resolve bash to WSL.
exec "${BASH:-bash}" "$CHECKER" --pre-push
HOOK_END

chmod +x "$TMPHOOK"
mv -f -- "$TMPHOOK" "$HOOK"
trap - EXIT
printf 'Installed LamaRaw privacy hook: %s\n' "$HOOK"
