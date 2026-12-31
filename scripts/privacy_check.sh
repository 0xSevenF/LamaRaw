#!/usr/bin/env bash
# LamaRaw privacy gate. No Python or external packages are required.
# Exit status: 0 = clean, 1 = findings, 2 = usage or scanning error.
set -u
set -o pipefail
export LC_ALL=C
umask 077

usage() {
 cat <<'HELP'
Usage: bash scripts/privacy_check.sh [options]

  --rev REF          Scan the committed tree at REF and commits reachable from REF.
                     Default: tracked working-tree files and commits reachable from HEAD.
  --staged           Scan the Git index instead of the working tree.
  --range A..B       Scan commit metadata only in this range.
  --history          Also scan file versions in the selected commit history.
  --all              Scan all local branches, local tags, HEAD, and their history.
  --allow FILE       Use FILE as the allowlist instead of the selected .privacy-allow.
  --summary          Print only counts per category (still exits 1 on findings).
  -h, --help         Show this help.

Set LAMARAW_PRIVATE_DENYLIST to an external file containing one literal private
string per line. Blank lines and lines starting with # are ignored. Matching is
fixed-string and case-insensitive. Simple git-filter-repo literal:/regex:
replacement files are also accepted; unsupported replacement rules fail closed.

Matched values are never printed. This script does not upload or modify anything.
HELP
}

die() { printf 'privacy_check: %s\n' "$*" >&2; exit 2; }

ORIG=$PWD
SELF=${BASH_SOURCE[0]}
if command -v cygpath >/dev/null 2>&1; then
 case $SELF in
  [A-Za-z]:[\\/]*) SELF=$(cygpath -u -- "$SELF") || exit 2;;
 esac
fi
case $SELF in
  /*) ;;
  *) SELF="$ORIG/$SELF" ;;
esac

MODE=work
REF=HEAD
RANGE=
HISTORY=0
ALLOW_OVERRIDE=
SUMMARY=0
PREPUSH=0
REFCOUNT=0

while [ "$#" -gt 0 ]; do
 case $1 in
  --rev) [ "$#" -ge 2 ] || die "--rev requires a value"; MODE=rev; REF=$2; shift 2;;
  --range) [ "$#" -ge 2 ] || die "--range requires a value"; RANGE=$2; [ -n "$RANGE" ] || die "empty range"; shift 2;;
  --staged) MODE=staged; shift;;
  --history) HISTORY=1; shift;;
  --all) MODE=all; HISTORY=1; shift;;
  --allow) [ "$#" -ge 2 ] || die "--allow requires a value"; ALLOW_OVERRIDE=$2; shift 2;;
  --summary) SUMMARY=1; shift;;
  --pre-push) PREPUSH=1; shift;;
  --ref-name) [ "$#" -ge 2 ] || die "--ref-name requires a value"; REFNAMES[REFCOUNT]=$2; REFCOUNT=$((REFCOUNT+1)); shift 2;;
  -h|--help) usage; exit 0;;
  *) die "unknown option (use --help)";;
 esac
done

absolutize() {
 local p=$1
 if command -v cygpath >/dev/null 2>&1; then
   case $p in
    [A-Za-z]:[\\/]*|\\\\*) p=$(cygpath -u -- "$p") || die "cannot convert Windows path";;
   esac
 fi
 case $p in
  /*) ;;
  *) p="$ORIG/$p";;
 esac
 ABS=$p
}

if [ -n "$ALLOW_OVERRIDE" ]; then
 absolutize "$ALLOW_OVERRIDE"
 ALLOW_OVERRIDE=$ABS
 [ -f "$ALLOW_OVERRIDE" ] && [ -r "$ALLOW_OVERRIDE" ] || die "cannot read allowlist"
fi

git() { command git --no-replace-objects -c core.quotepath=false "$@"; }

ROOT=$(git rev-parse --show-toplevel 2>/dev/null) || die "run inside a Git working tree"
cd "$ROOT" || die "cannot enter repository"
ROOT=$(pwd -P)

TMP=$(mktemp -d "${TMPDIR:-/tmp}/lamaraw-privacy.XXXXXXXXXX") || die "cannot create temporary directory"
cleanup() { rm -rf -- "$TMP"; }
trap cleanup EXIT
trap 'exit 2' HUP INT TERM

: > "$TMP/rawentries"
: > "$TMP/entries"
: > "$TMP/batch"
: > "$TMP/pending"
: > "$TMP/map"
: > "$TMP/denyhits"

resolve_commit() {
 case $1 in ''|-*) die "invalid revision";; esac
 git rev-parse --verify --quiet "$1^{commit}" 2>/dev/null || die "cannot resolve revision to a commit"
}

is_zero() {
 case $1 in *[!0]*|'') return 1;; *) return 0;; esac
}

if [ "$PREPUSH" -eq 1 ]; then
 [ "$MODE" = work ] || die "--pre-push cannot be combined with a scan mode"
 cat > "$TMP/push" || die "cannot read pre-push input"
 status=0
 while IFS=' ' read -r local_ref local_oid remote_ref remote_oid extra || [ -n "${local_ref:-}" ]; do
   [ -n "${local_ref:-}" ] || continue
   remote_oid=${remote_oid%$'\r'}
   case "$local_oid$remote_oid" in *[!0-9a-fA-F]*) die "invalid pre-push object id";; esac
   [ -n "$local_oid" ] && [ -n "$remote_oid" ] || die "invalid pre-push input"
   if is_zero "$local_oid"; then continue; fi
   type=$(git cat-file -t "$local_oid" 2>/dev/null) || die "cannot read pushed object"
   case $type in commit|tag) ;; *) die "pushing a standalone tree or blob is not supported by this check";; esac

   set -- --rev "$local_oid" --history --ref-name "$local_ref" --ref-name "$remote_ref"
   if ! is_zero "$remote_oid" && base=$(git rev-parse --verify --quiet "$remote_oid^{commit}" 2>/dev/null); then
      tip=$(resolve_commit "$local_oid") || exit 2
      set -- "$@" --range "$base..$tip"
   fi
   [ "$SUMMARY" -eq 0 ] || set -- "$@" --summary
   [ -z "$ALLOW_OVERRIDE" ] || set -- "$@" --allow "$ALLOW_OVERRIDE"
   # The current directory is the repository root; relative denylist paths
   # must retain their original meaning.
   (cd "$ORIG" && exec "${BASH:-bash}" "$SELF" "$@") </dev/null
   rc=$?
   if [ "$rc" -gt "$status" ]; then status=$rc; fi
 done < "$TMP/push"
 exit "$status"
fi

encode() {
 local s=$1 out='' i c
 case $s in
  *[%$'\t\n\r']*)
    for ((i=0; i<${#s}; i++)); do
      c=${s:i:1}
      case $c in
       %) out+='%25';;
       $'\t') out+='%09';;
       $'\n') out+='%0A';;
       $'\r') out+='%0D';;
       *) out+=$c;;
      esac
    done
    ENC=$out
    ;;
  *) ENC=$s;;
 esac
}

decode() {
 local s=$1 out='' c
 if [[ $s != *%* ]]; then DEC=$s; return; fi
 while [ -n "$s" ]; do
   c=${s:0:1}
   if [ "$c" = % ]; then
      case ${s:1:2} in
       25) out+='%'; s=${s:3}; continue;;
       09) out+=$'\t'; s=${s:3}; continue;;
       0A) out+=$'\n'; s=${s:3}; continue;;
       0D) out+=$'\r'; s=${s:3}; continue;;
      esac
   fi
   out+=$c
   s=${s:1}
 done
 DEC=$out
}

# kind, source, object id, mode, encoded path, context
emit() { printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$1" "$2" "$3" "$4" "$5" "$6" >> "$TMP/rawentries"; }

add_tree() {
 local commit=$1 entry meta mode type oid path
 git ls-tree -r -z --full-tree "$commit" > "$TMP/list" || die "cannot list revision"
 while IFS= read -r -d '' entry; do
   meta=${entry%%$'\t'*}
   path=${entry#*$'\t'}
   read -r mode type oid <<< "$meta"
   encode "$path"
   if [ "$mode" = 160000 ]; then
      emit file empty - "$mode" "$ENC" ""
   else
      emit file git "$oid" "$mode" "$ENC" ""
   fi
 done < "$TMP/list"
}

add_tag_chain() {
 local oid=$1 type
 while :; do
   type=$(git cat-file -t "$oid" 2>/dev/null) || die "cannot read tag or revision"
   [ "$type" = tag ] || break
   emit tag git "$oid" - "" ""
   oid=$(git cat-file tag "$oid" | awk 'NR==1 && $1=="object" {print $2}') || die "cannot read tag"
   [ -n "$oid" ] || die "invalid annotated tag"
 done
 case $type in commit) ;; *) die "tags must point to a commit";; esac
}

HAS_HEAD=0
if git rev-parse --verify --quiet HEAD >/dev/null 2>&1; then HAS_HEAD=1; fi
TIP=
: > "$TMP/tips"

if [ "$MODE" = rev ]; then
 case $REF in ''|-*) die "invalid revision";; esac
 original=$(git rev-parse --verify --quiet "$REF" 2>/dev/null) || die "cannot resolve revision"
 TIP=$(resolve_commit "$REF") || exit 2
 if [ "$original" != "$TIP" ]; then
   add_tag_chain "$original"
 fi
 printf '%s\n' "$TIP" > "$TMP/tips"
 add_tree "$TIP"
elif [ "$MODE" = all ]; then
 git for-each-ref --format='%(objectname) %(refname)' refs/heads refs/tags > "$TMP/refs" || die "cannot list refs"
 if [ "$HAS_HEAD" -eq 1 ]; then printf '%s HEAD\n' "$(git rev-parse HEAD)" >> "$TMP/refs"; fi
 while IFS=' ' read -r oid refname; do
   [ -n "$oid" ] || continue
   add_tag_chain "$oid"
   commit=$(resolve_commit "$oid") || exit 2
   printf '%s\n' "$commit" >> "$TMP/tips"
   encode "$refname"
   emit ref empty - - "$ENC" ""
   add_tree "$commit"
 done < "$TMP/refs"
 if [ "$HAS_HEAD" -eq 1 ]; then TIP=$(git rev-parse HEAD); fi
else
 if [ "$HAS_HEAD" -eq 1 ]; then
   TIP=$(git rev-parse HEAD)
   printf '%s\n' "$TIP" > "$TMP/tips"
 fi
 git ls-files --stage -z > "$TMP/list" || die "cannot list index"
 : > "$TMP/changed"
 if [ "$MODE" = work ]; then
   git ls-files -m -z > "$TMP/changed" || die "cannot list modified files"
   # Do not trust assume-unchanged flags: inspect those working files directly.
   git ls-files -v -z > "$TMP/flags" || die "cannot list index flags"
   while IFS= read -r -d '' entry; do
      flag=${entry:0:1}
      case $flag in
       [a-z]) printf '%s\0' "${entry:2}" >> "$TMP/changed";;
      esac
   done < "$TMP/flags"
 fi

 : > "$TMP/changed-encoded"
 while IFS= read -r -d '' entry; do
   encode "$entry"
   printf '%s\n' "$ENC" >> "$TMP/changed-encoded"
 done < "$TMP/changed"

 while IFS= read -r -d '' entry; do
   meta=${entry%%$'\t'*}
   path=${entry#*$'\t'}
   read -r mode oid stage <<< "$meta"
   [ "$stage" = 0 ] || die "index contains unresolved merge conflicts"
   encode "$path"
   if [ "$mode" = 160000 ]; then
      emit file empty - "$mode" "$ENC" ""
   else
      emit file git "$oid" "$mode" "$ENC" ""
   fi
 done < "$TMP/list"

 if [ "$MODE" = work ] && [ -s "$TMP/changed-encoded" ]; then
   awk -F '\t' '
     FILENAME==ARGV[1] { changed[$0]=1; next }
     {
       if (!($5 in changed)) { print; next }
       printf "working\twork\t%s\t%s\t%s\t\n", $3, $4, $5
       printf "file\tgit\t%s\t%s\t%s\tstaged\n", $3, $4, $5
     }' "$TMP/changed-encoded" "$TMP/rawentries" > "$TMP/selected" || die "cannot select working files"
   mv "$TMP/selected" "$TMP/rawentries"

   : > "$TMP/resolved"
   while IFS=$'\t' read -r kind source oid mode path ctx; do
     if [ "$kind" = working ]; then
       decode "$path"
       actual=$DEC
       parent=$actual
       while [[ $parent == */* ]]; do
          parent=${parent%/*}
          [ ! -L "$parent" ] || die "a tracked working file is beneath a symbolic link; scan --staged or --rev HEAD"
       done
       if [ -L "$actual" ]; then
          printf 'file\tlink\t-\t120000\t%s\t\n' "$path" >> "$TMP/resolved"
       elif [ -f "$actual" ]; then
          [ -r "$actual" ] || die "cannot read a tracked working file"
          printf 'file\twork\t-\t%s\t%s\t\n' "$mode" "$path" >> "$TMP/resolved"
       elif [ ! -e "$actual" ]; then
          : # Deleted from the working tree; retain the staged index copy.
       else
          die "a tracked working file is not a regular file"
       fi
     else
       printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$kind" "$source" "$oid" "$mode" "$path" "$ctx" >> "$TMP/resolved"
     fi
   done < "$TMP/rawentries"
   mv "$TMP/resolved" "$TMP/rawentries"
 fi
fi

: > "$TMP/commits"
if [ -n "$RANGE" ]; then
 case $RANGE in
  *...*) die "--range must have the form A..B";;
  *..*) ;;
  *) die "--range must have the form A..B";;
 esac
 left=${RANGE%%..*}
 right=${RANGE#*..}
 [ -n "$left" ] && [ -n "$right" ] || die "--range must have the form A..B"
 A=$(resolve_commit "$left") || exit 2
 B=$(resolve_commit "$right") || exit 2
 git rev-list "$A..$B" -- > "$TMP/commits" || die "cannot list commit range"
elif [ -s "$TMP/tips" ]; then
 git rev-list --stdin -- < "$TMP/tips" > "$TMP/commits" || die "cannot list commits"
fi

if [ -s "$TMP/commits" ]; then
 shallow=$(git rev-parse --is-shallow-repository 2>/dev/null || printf false)
 [ "$shallow" != true ] || die "shallow repository: fetch full history (GitHub Actions fetch-depth: 0)"
fi

while IFS= read -r oid; do
 emit commit git "$oid" - "" ""
done < "$TMP/commits"

if [ "$HISTORY" -eq 1 ] && [ -s "$TMP/commits" ]; then
 # -m includes changes introduced by merge commits against every parent.
 git log --stdin --format='C%H' --raw -z --no-abbrev --root --no-renames -m \
   --no-ext-diff --no-textconv --no-show-signature --ignore-submodules=none \
   < "$TMP/commits" > "$TMP/history" || die "cannot list historical files"

 current=''
 expect=0
 oldmeta=''
 while IFS= read -r -d '' entry; do
   if [ "$expect" -eq 1 ]; then
      oldmeta=${oldmeta#:}
      read -r oldmode mode oldoid oid change <<< "$oldmeta"
      expect=0
      case $change in D) continue;; esac
      encode "$entry"
      if [ "$mode" = 160000 ]; then
         emit file empty - "$mode" "$ENC" "$current"
      else
         emit file git "$oid" "$mode" "$ENC" "$current"
      fi
      continue
   fi
   while [ "${entry:0:1}" = $'\n' ]; do entry=${entry:1}; done
   case $entry in
    :*) oldmeta=$entry; expect=1;;
    C*) current=${entry#C};;
    '') ;;
    *) die "cannot parse historical file list";;
   esac
 done < "$TMP/history"
 [ "$expect" -eq 0 ] || die "incomplete historical file list"
fi

i=0
while [ "$i" -lt "$REFCOUNT" ]; do
 encode "${REFNAMES[i]}"
 emit ref empty - - "$ENC" ""
 i=$((i+1))
done

awk -F '\t' '
 {
   key=$1 SUBSEP $2 SUBSEP $3 SUBSEP $5
   if ($1=="file" && $2=="git") {
      if (key in seen) next
      seen[key]=1
   } else if ($1=="tag" || $1=="ref" || $1=="commit") {
      if (key in seen) next
      seen[key]=1
   }
   print
 }' "$TMP/rawentries" > "$TMP/entries" || die "cannot prepare scan entries"

PENDING=0
flush_objects() {
 if [ "$PENDING" -gt 0 ]; then
   git cat-file --batch < "$TMP/pending" >> "$TMP/batch" || die "cannot read Git objects"
   : > "$TMP/pending"
   PENDING=0
 fi
}

append_local() {
 local actual=$1 kind=$2 size target
 if [ "$kind" = empty ]; then
   printf '%040d blob 0\n\n' 0 >> "$TMP/batch"
   return
 fi
 if [ "$kind" = link ]; then
   target=$(readlink -- "$actual"; printf x) || die "cannot read symbolic link"
   target=${target%x}
   target=${target%$'\n'}
   printf '%s' "$target" > "$TMP/local"
 else
   cat -- "$actual" > "$TMP/local" || die "cannot read working file"
 fi
 size=$(wc -c < "$TMP/local") || die "cannot determine file size"
 size=${size//[[:space:]]/}
 printf '%040d blob %s\n' 0 "$size" >> "$TMP/batch"
 cat "$TMP/local" >> "$TMP/batch"
 printf '\n' >> "$TMP/batch"
}

while IFS=$'\t' read -r kind source oid mode path ctx; do
 if [ "$source" = git ]; then
   printf '%s\n' "$oid" >> "$TMP/pending"
   PENDING=$((PENDING+1))
 else
   flush_objects
   decode "$path"
   append_local "$DEC" "$source"
 fi
done < "$TMP/entries"
flush_objects

: > "$TMP/allow"
if [ -n "$ALLOW_OVERRIDE" ]; then
 cat "$ALLOW_OVERRIDE" > "$TMP/allow" || die "cannot read allowlist"
elif [ "$MODE" = rev ] || [ "$MODE" = all ]; then
 if [ -n "$TIP" ]; then
   git ls-tree -z "$TIP" -- .privacy-allow > "$TMP/allow-entry" || die "cannot inspect allowlist"
   if [ -s "$TMP/allow-entry" ]; then
      IFS= read -r -d '' entry < "$TMP/allow-entry"
      case $entry in 100644\ *|100755\ *) ;; *) die ".privacy-allow must be a regular file";; esac
      git cat-file blob "$TIP:.privacy-allow" > "$TMP/allow" || die "cannot read allowlist"
   fi
 fi
elif [ "$MODE" = staged ]; then
 git ls-files --stage -z -- .privacy-allow > "$TMP/allow-entry" || die "cannot inspect allowlist"
 if [ -s "$TMP/allow-entry" ]; then
   IFS= read -r -d '' entry < "$TMP/allow-entry"
   case $entry in 100644\ *|100755\ *) ;; *) die ".privacy-allow must be a regular file";; esac
   git cat-file blob :.privacy-allow > "$TMP/allow" || die "cannot read allowlist"
 fi
else
 if [ -L .privacy-allow ]; then die ".privacy-allow must be a regular file"; fi
 if [ -e .privacy-allow ]; then
   cat .privacy-allow > "$TMP/allow" || die "cannot read allowlist"
 fi
fi

DENY=0
if [ -n "${LAMARAW_PRIVATE_DENYLIST:-}" ]; then
 absolutize "$LAMARAW_PRIVATE_DENYLIST"
 denypath=$ABS
 [ -f "$denypath" ] && [ -r "$denypath" ] || die "LAMARAW_PRIVATE_DENYLIST is not a readable file"
 links=0
 while [ -L "$denypath" ]; do
   links=$((links+1))
   [ "$links" -le 20 ] || die "too many symbolic links in denylist path"
   target=$(readlink -- "$denypath") || die "cannot resolve denylist"
   case $target in /*) denypath=$target;; *) denypath="$(dirname -- "$denypath")/$target";; esac
 done
 deny_dir=$(cd "$(dirname -- "$denypath")" && pwd -P) || die "cannot resolve denylist directory"
 denypath="$deny_dir/$(basename -- "$denypath")"
 case $denypath in
  "$ROOT"/*) die "LAMARAW_PRIVATE_DENYLIST must be outside the repository";;
 esac
 cat > "$TMP/deny.awk" <<'LAMARAW_DENY_AWK'
# Convert a private denylist into fixed strings. Never print private values.
function err(msg) {
 print "privacy_check: denylist line " NR ": " msg > "/dev/stderr"
 bad=1
 exit 2
}
function out(s) {
 if(s=="") err("empty search string")
 if(!(s in seen)) {seen[s]=1; print s; count++}
}
function unescape(s,   outstr,i,c,nxt) {
 outstr=""
 for(i=1;i<=length(s);i++) {
  c=substr(s,i,1)
  if(c=="\\") {
   if(i==length(s)) err("unsupported trailing escape in replacement rule")
   nxt=substr(s,i+1,1)
   if(nxt ~ /[A-Za-z0-9]/) err("unsupported escape in replacement rule; use plain literal lines")
   outstr=outstr nxt
   i++
  } else {
   if(index(".^$*+?()[]{}|",c)) err("unsupported replacement rule; use plain literal lines")
   outstr=outstr c
  }
 }
 return outstr
}
function expand(s, prefix,   p,j,inner,best) {
 # Expand simple optional noncapturing groups, such as (?:prefix )?.
 if(match(s,/\(\?:[^()]*\)\?/)) {
   p=RSTART
   inner=substr(s,p+3,RLENGTH-5)
   prefix=prefix unescape(substr(s,1,p-1))
   rest=substr(s,p+RLENGTH)
   expand(rest,prefix)
   expand(rest,prefix unescape(inner))
   return
 }
 out(prefix unescape(s))
}
BEGIN { bad=0; count=0 }
{
 sub(/\r$/,"")
 if(NR==1) sub(/^\357\273\277/,"")
 if($0=="" || $0 ~ /^[ \t]*$/) next
 if($0 ~ /^#/) next

 if($0 ~ /^(literal|regex|glob):/) {
   kind=substr($0,1,index($0,":")-1)
   s=substr($0,index($0,":")+1)
   p=index(s,"==>")
   if(p) s=substr(s,1,p-1)
   if(kind=="literal") {out(s); next}
   if(kind=="glob") err("glob replacement rules are unsupported; use plain literal lines")
   while(match(s,/^\(\?[aiuLms]+\)/)) s=substr(s,RLENGTH+1)
   changed=1
   while(changed) {
      changed=0
      if(match(s,/^\(\?<[!]?[^)]*\)/) || match(s,/^\(\?<![^)]*\)/)) {
          s=substr(s,RLENGTH+1); changed=1
      }
      if(match(s,/^\(\?[!<][^)]*\)/)) {
          s=substr(s,RLENGTH+1); changed=1
      }
      if(substr(s,1,2)=="\\b") {s=substr(s,3); changed=1}
      if(match(s,/\(\?![^)]*\)$/)) {s=substr(s,1,RSTART-1); changed=1}
      if(match(s,/\(\?<![^)]*\)$/)) {s=substr(s,1,RSTART-1); changed=1}
      if(length(s)>=2 && substr(s,length(s)-1)=="\\b") {s=substr(s,1,length(s)-2); changed=1}
   }
   expand(s,"")
   next
 }
 out($0)
}
END {
 if(bad) exit 2
 if(count==0) {
   print "privacy_check: denylist contains no search strings" > "/dev/stderr"
   exit 2
 }
}
LAMARAW_DENY_AWK
 awk -f "$TMP/deny.awk" "$denypath" > "$TMP/deny" || die "invalid private denylist"
 DENY=1
fi

cat > "$TMP/scan.awk" <<'LAMARAW_SCAN_AWK'
# LamaRaw privacy scanner. Input files are prepared by privacy_check.sh.
BEGIN {
  # Read and write binary Git objects unchanged on Windows; no text-mode CR/LF conversion.
  BINMODE = 3
  BS = sprintf("%c", 92)
  TAB = sprintf("%c", 9)
  CR = sprintf("%c", 13)
  NUL = sprintf("%c", 0)
  ESC = sprintf("%c", 29)
  line_had_nul = 0
  H = "[0-9a-f]"

  desc["email"] = "email address is not a GitHub noreply address or allowlisted"
  desc["commit-email"] = "commit author, committer, or tagger email is not allowed"
  desc["windows-path"] = "Windows user or personal-folder path"
  desc["unix-path"] = "Unix or macOS user home path"
  desc["workspace-path"] = "local agent workspace path"
  desc["private-ip"] = "private IPv4 address"
  desc["ip-port"] = "IPv4 address with a port"
  desc["url-credentials"] = "URL contains embedded credentials"
  desc["agent-id"] = "internal agent link or identifier"
  desc["photo-name"] = "camera-style photo file name"
  desc["hardware"] = "CPU or machine model identifier"
  desc["secret"] = "token or private key"
  desc["private-denylist"] = "matches the external private denylist"
  desc["binary"] = "binary or executable file"
  desc["python-cache"] = "Python bytecode or cache file"
  desc["raw-file"] = "RAW image or photo file"
  desc["sample-manifest"] = "private sample manifest or sample data list"
  desc["benchmark-result"] = "benchmark result file"
  desc["large-file"] = "file exceeds 1 MiB"
  desc["secret-file"] = "credential or private denylist file"
  desc["unsafe-name"] = "file name contains control characters"

  filecats = "binary python-cache raw-file sample-manifest benchmark-result large-file"
  rawext = "dng nef nrw cr2 cr3 crw arw sr2 srf srw raf pef orf ori rw2 rwl iiq 3fr fff gpr x3f erf kdc dcr mef mos mrw raw rwz r3d bay ari cxi dxo ein qtk obm ptx phx pxn rdc"
  photoext = rawext " jpg jpeg heic heif avif webp jxl"
  binext = "exe dll so dylib a lib o obj pyc pyo pyd pyc class jar war wasm pdb bin rbcd zip gz tgz bz2 xz 7z rar tar bundle dat db sqlite sqlite3 msi dmg app com scr elf out pch ipch exp nupkg whl png tif tiff bmp gif ico pdf"
  rawalt = alt(rawext)
  imagealt = alt(photoext " tif tiff")
  photoext_re = "[a-z0-9_.-]+\\.(" imagealt ")"

  win_re = "[a-z]:/+users/+"
  msys_re = "/(mnt/)?[a-z]/+users/+"
  folder_re = "/+(desktop|downloads|pictures)/+"
  unix_re = "/(home|users)/[a-z0-9_.-]+"
  ws_re = "/w" "orkspace/[a-z0-9_.-]+"
  agent_re = "bc-" rep(H,8) "(-" rep(H,4) "-" rep(H,4) "-" rep(H,4) "-" rep(H,12) ")?"
  photo_re = "(dscf|dscn|dsc|dsf|imgp|img|imgn|_mg|sam|pxl|gopr|dji|cimg|pict|mvimg|kif)[_-]?[0-9][0-9][0-9]+"
  pan_re = "[pl][0-9][0-9][0-9][0-9][0-9][0-9][0-9]"
  hw_re = "((amd[ _-]+)?(ry" "zen|th" "readripper|ep" "yc|at" "hlon)|((intel[ _-]+)?(xe" "on|ce" "leron|pe" "ntium))|ap" "ple[ _-]+m[0-9]+|m[0-9]+[ _-]+(pro|max|ul" "tra)|co" "re[ _-]*(ul" "tra[ _-]*[0-9]|i[3579])|i[3579][- ][0-9][0-9][0-9][0-9]+[a-z]*|ul" "tra[ _-]*[579][ _-]+[0-9][0-9][0-9][a-z]*|co" "rtex[- _][axrm][0-9]+[a-z]*|ra" "deon|ge" "force|ir" "is[ _-]+xe|nv" "idia|qu" "adro|te" "sla[ _-]+[a-z]?[0-9]+|(rtx|gtx)[ _-]*[0-9][0-9][0-9]+|sn" "apdragon[ _-]+[0-9x][a-z0-9]*|gr" "aviton[0-9]*|ne" "overse[ _-]+[a-z0-9]+|am" "pere[ _-]+(altra|one)|ma" "cbook[ _-]+(pro|air)|th" "inkpad|de" "sktop-[a-z0-9][a-z0-9][a-z0-9][a-z0-9][a-z0-9]+|la" "ptop-[a-z0-9][a-z0-9][a-z0-9][a-z0-9][a-z0-9]+)"
  host_re = "(hostname|computername|machine_name|machine-name)[\"']?[ ]*[:=][ ]*[\"']?[a-z0-9][a-z0-9_.-]*"

  tok1 = "gh" "[pousr]_" rep("[A-Za-z0-9_]",20) "[A-Za-z0-9_]*"
  tok2 = "github" "_pat_" rep("[A-Za-z0-9_]",20) "[A-Za-z0-9_]*"
  tok3 = "(AK" "IA|AS" "IA)[A-Z0-9]" rep("[A-Z0-9]",15)
  tok4 = "-----BEGIN " "([A-Z0-9]+ )*PRIVATE KEY( BLOCK)?-----"
  tok5 = "xox" "[baprs]-" rep("[A-Za-z0-9-]",10) "[A-Za-z0-9-]*"
  tok6 = "AI" "za" rep("[A-Za-z0-9_-]",35)
  re_sk = "sk" "-([A-Za-z0-9_-])" rep("[A-Za-z0-9_-]",31) "[A-Za-z0-9_-]*"
  aws_re = "(aws_secret_access_key|aws_secret_key|secret_access_key)[\"']?[ ]*[:=][ ]*[\"']?" rep("[A-Za-z0-9/+=]",40)

  textfile = tmp "/text"
  printf "" > textfile
  state = 0
  objn = 0
  globaln = 0
  load_allow()
  load_entries()
}

function rep(s, n,   out, i) { out=""; for(i=0;i<n;i++) out=out s; return out }
function has(list, item) { return item != "" && index(" " list " ", " " item " ") > 0 }
function alt(list,   a,n,i,out,seen) {
 n=split(list,a," "); out=""
 for(i=1;i<=n;i++) if(!(a[i] in seen)) { seen[a[i]]=1; out=out (out=="" ? "" : "|") a[i] }
 return out
}
function fail(msg) { print "privacy_check: " msg > "/dev/stderr"; fatal=1; exit 2 }

function decode(s,   out,i,c,t) {
 if (!index(s,"%")) return s
 out=""
 for(i=1;i<=length(s);i++) {
   c=substr(s,i,1)
   if(c=="%") {
     t=substr(s,i+1,2)
     if(t=="25") {out=out "%"; i+=2; continue}
     if(t=="09") {out=out TAB; i+=2; continue}
     if(t=="0A") {out=out "\n"; i+=2; continue}
     if(t=="0D") {out=out CR; i+=2; continue}
   }
   out=out c
 }
 return out
}

function globre(g,   out,i,c) {
 out="^"
 for(i=1;i<=length(g);i++) {
   c=substr(g,i,1)
   if(c=="*") out=out ".*"
   else if(c=="?") out=out "."
   else {
     if(index(".^$+()[]{}|\\",c)) out=out BS
     out=out c
   }
 }
 return out "$"
}

function load_allow(   line,n,cat,scope0,val,rest,p) {
 if(allowfile=="") return
 n=0
 while((p=getline line < allowfile)>0) {
   n++
   sub(/\r$/,"",line)
   if(n==1) sub(/^\357\273\277/,"",line)
   if(line ~ /^[ \t]*$/ || line ~ /^[ \t]*#/) continue
   sub(/^[ \t]+/,"",line)
   if(line !~ /^[a-z-]+[ \t]+[^ \t]+/) fail(".privacy-allow line " n ": invalid rule")
   match(line,/^[a-z-]+/)
   cat=substr(line,1,RLENGTH)
   rest=substr(line,RLENGTH+1); sub(/^[ \t]+/,"",rest)
   match(rest,/^[^ \t]+/)
   scope0=substr(rest,1,RLENGTH)
   val=substr(rest,RLENGTH+1)
   sub(/^[ \t]+/,"",val)
   if(!(cat in desc) || cat=="private-denylist" || cat=="secret" || cat=="secret-file" || cat=="unsafe-name")
      fail(".privacy-allow line " n ": category cannot be allowlisted or is unknown")
   if(has(filecats,cat)) {
      if(val!="" && val!="*") fail(".privacy-allow line " n ": file rules take only a category and a path glob")
   } else {
      if(val=="" || val=="*") fail(".privacy-allow line " n ": content rules require an exact value")
   }
   na++
   acat[na]=cat; ascope[na]=scope0; aval[na]=val
   aglob[na]=globre(scope0)
 }
 close(allowfile)
}

function allowed(cat,path,val,   i) {
 for(i=1;i<=na;i++) {
   if(acat[i]!=cat && !(cat=="commit-email" && acat[i]=="email" && ascope[i]=="*")) continue
   if(path !~ aglob[i]) continue
   if(has(filecats,cat)) return 1
   if(tolower(aval[i])==tolower(val)) return 1
 }
 return 0
}

function load_entries(   line,a,n) {
 while((n=getline line < entries)>0) {
   ne++
   split(line,a,TAB)
   ekind[ne]=a[1]; eoid[ne]=a[3]; emode[ne]=a[4]
   epath[ne]=decode(a[5]); ectx[ne]=a[6]
 }
 close(entries)
}

function add(cat,line,val,   key) {
 if(cat!="private-denylist" && cat!="secret" && cat!="secret-file") {
   if(allowed(cat,scope,val)) return
   # An approval recorded in .privacy-allow necessarily contains the approved value.
   if(curkind=="file" && curpath==".privacy-allow" && allowline!="") {
      if(allow_self(cat,val)) return
   }
 }
 if(iskindname && !has(filecats,cat) && cat!="secret-file") badpath[curpath]=1
 key=curid SUBSEP line SUBSEP cat
 if(key in seen) return
 seen[key]=1
 nf++
 fcat[nf]=cat; fline[nf]=line; fid[nf]=curid
 fpath[nf]=curpath; fkind[nf]=curkind; foid[nf]=curoid; fctx[nf]=curctx
 counts[cat]++
}

function allow_self(cat,val,   i) {
 for(i=1;i<=na;i++) {
   if((acat[i]==cat || (acat[i]=="commit-email" && cat=="email")) && tolower(aval[i])==tolower(val)) return 1
 }
 return 0
}

function ch(s,p) {
 if(p<1 || p>length(s)) return ""
 return substr(s,p,1)
}
function alnum(c) { return c!="" && c ~ /[A-Za-z0-9]/ }
function word(c) { return c!="" && c ~ /[A-Za-z0-9_]/ }

function noreply(e) {
 return tolower(e) ~ /^[a-z0-9_%+-][a-z0-9._%+-]*@users\.noreply\.github\.com$/
}

function identity(line,   restid,endid,startid,ii,em,nm) {
 restid=line
 sub(/^[a-z]+[ \t]+/,"",restid)
 endid=0
 for(ii=length(restid);ii>=1;ii--) if(substr(restid,ii,1)==">") {endid=ii; break}
 startid=0
 if(endid) for(ii=endid-1;ii>=1;ii--) if(substr(restid,ii,1)=="<") {startid=ii; break}
 if(!startid || !endid) {
    add("commit-email",0,"")
    return
 }
 em=substr(restid,startid+1,endid-startid-1)
 if(!noreply(em)) add("commit-email",0,em)
 nm=substr(restid,1,startid-1)
 if(nm!="") scanline(nm,0)
 record(restid,0)
}

function emails(s,line,   pos,q,at,l,r,rest,lp,dom,e,tld,parts,n) {
 if(!index(s,"@")) return
 pos=1
 while(pos<=length(s)) {
   rest=substr(s,pos)
   q=index(rest,"@")
   if(!q) break
   at=pos+q-1
   pos=at+1
   l=at-1
   while(l>=1 && ch(s,l) ~ /[A-Za-z0-9._%+-]/) l--
   l++
   lp=substr(s,l,at-l)
   sub(/^[^A-Za-z0-9_]+/,"",lp)
   if(lp=="") continue
   r=at+1
   while(r<=length(s) && ch(s,r) ~ /[A-Za-z0-9.-]/) r++
   dom=substr(s,at+1,r-at-1)
   sub(/[.-]+$/,"",dom)
   if(dom=="") continue
   n=split(dom,parts,".")
   tld=parts[n]
   if(n>=2) {
      if(tld !~ /^[A-Za-z][A-Za-z]+$/) continue
   } else {
      if(tolower(dom) !~ /^(localhost|local|internal|lan)$/) continue
   }
   e=lp "@" dom
   if(!noreply(e)) add("email",line,e)
 }
}

function extend(s,p,len,   e,c) {
 e=p+len-1
 while(e<length(s)) {
   c=substr(s,e+1,1)
   if(c ~ /[[:space:]"'<>|,;(){}\[\]]/) break
   if(c==sprintf("%c",96)) break
   e++
 }
 while(e>=p+len && substr(s,e,1) ~ /[.:!?]/) e--
 return substr(s,p,e-p+1)
}

function matches(cat,s,re,line,   off,p,m,prev,nxt,rest,step,val,ok,parts,n,i,valid,port,tail,base,ext,mtail) {
 off=0
 rest=s
 while(rest!="" && match(rest,re)) {
   p=off+RSTART
   m=substr(rest,RSTART,RLENGTH)
   step=RSTART+RLENGTH-1
   prev=ch(s,p-1)
   nxt=ch(s,p+length(m))
   ok=1
   val=m

   if(cat=="windows-path") {
      if(alnum(prev)) ok=0
      val=extend(s,p,length(m))
   } else if(cat=="unix-path" || cat=="workspace-path") {
      if(alnum(prev) || prev=="_" || prev=="." || prev=="-") ok=0
      if(cat=="unix-path" && prev==":") ok=0
      val=extend(s,p,length(m))
   } else if(cat=="private-ip") {
      n=split(m,parts,".")
      valid=1
      for(i=1;i<=4;i++) {
        if(length(parts[i])>3 || parts[i]+0>255) valid=0
      }
      if(alnum(prev) || prev=="_" || prev==".") valid=0
      if(alnum(nxt) || nxt=="_") valid=0
      if(nxt=="." && ch(s,p+length(m)+1) ~ /[0-9]/) valid=0
      ok=0
      if(valid) {
        port=""
        tail=substr(s,p+length(m),8)
        if(match(tail,/^:[0-9]+/)) {
          port=substr(tail,2,RLENGTH-1)
          if(length(port)>5 || port+0<1 || port+0>65535) port=""
          else if(ch(s,p+length(m)+1+length(port)) ~ /[A-Za-z0-9_]/) port=""
        }
        if(parts[1]+0==10 || (parts[1]+0==172 && parts[2]+0>=16 && parts[2]+0<=31) ||
           (parts[1]+0==192 && parts[2]+0==168) ||
           (parts[1]+0==169 && parts[2]+0==254) ||
           (parts[1]+0==100 && parts[2]+0>=64 && parts[2]+0<=127))
             add("private-ip",line,m)
        if(port!="") add("ip-port",line,m ":" port)
      }
   } else if(cat=="photo-name") {
      if(alnum(prev)) ok=0
      if(alnum(nxt)) ok=0
   } else if(cat=="agent-id") {
      if(word(prev) || word(nxt)) ok=0
      # Abbreviated identifiers must contain both a letter and a digit.
      if(length(m)==11) {
        base=substr(m,4)
        if(base !~ /[0-9]/ || base !~ /[a-f]/) ok=0
      }
   } else if(cat=="hardware") {
      if(alnum(prev) || alnum(nxt)) ok=0
      if(ok) {
        tail=substr(s,p+length(m))
        if(match(tail,/^[ _-]+[0-9]+([ _-]+[0-9]+[a-z0-9]*)?/)) {
           m=m substr(tail,1,RLENGTH)
           tail=substr(s,p+length(m))
        }
        if(match(tail,/^[ -](xtx|xt|x3d|ti|super|pro|max|ultra|elite)/)) {
           ext=substr(tail,1,RLENGTH)
           mtail=ch(tail,RLENGTH+1)
           if(!alnum(mtail)) m=m ext
        }
        val=m
      }
   } else if(cat=="secret") {
      if(word(prev) && substr(m,1,5)!="-----") ok=0
   }
   if(ok) add(cat,line,val)
   off += step
   rest=substr(s,off+1)
 }
}

function credentials(s,line,   pos,q,start,end,auth,at,i,c,userinfo) {
 pos=1
 while(pos<=length(s)) {
   q=index(substr(s,pos),"://")
   if(!q) break
   start=pos+q-1+3
   end=start
   while(end<=length(s)) {
      c=substr(s,end,1)
      if(c ~ /[[:space:]\/?#"'<>]/ || c==sprintf("%c",96)) break
      end++
   }
   auth=substr(s,start,end-start)
   at=0
   for(i=1;i<=length(auth);i++) if(substr(auth,i,1)=="@") at=i
   if(at>1) {
      userinfo=substr(auth,1,at-1)
      if(index(userinfo,":")>0) add("url-credentials",line,auth)
   }
   pos=start
 }
}

function photo_extensions(low,line,   rest,off,p,m,base,dot,nxt,di) {
 if(!index(low,".")) return
 rest=low; off=0
 while(rest!="" && match(rest,photoext_re)) {
   p=off+RSTART
   m=substr(rest,RSTART,RLENGTH)
   off=p+RLENGTH-1
   rest=substr(low,off+1)
   nxt=ch(low,p+length(m))
   if(alnum(nxt) || nxt=="_") continue
   dot=0
   for(di=length(m);di>=1;di--) if(substr(m,di,1)==".") {dot=di; break}
   base=substr(m,1,dot-1)
   while(index(base,".")) base=substr(base,index(base,".")+1)
   if(length(base)==8 && base ~ /^[a-z0-9_][a-z0-9_][a-z0-9_][a-z0-9_][0-9][0-9][0-9][0-9]$/) {
      if(base !~ /^(test|file|fake|demo|temp|none|data|mock)[0-9][0-9][0-9][0-9]$/)
         add("photo-name",line,base)
   }
   if(base ~ /^(19|20)[0-9][0-9][01][0-9][0-3][0-9][_-]?[0-9]*/)
      add("photo-name",line,base)
 }
}

function scanline(s,line,   low,p) {
 if(s=="") return
 low=tolower(s)
 emails(s,line)

 if(index(low,"/") || index(low,BS)) {
   p=low
   gsub(/\\/,"/",p)
   if(index(p,"users/")) {
      matches("windows-path",p,win_re,line)
      matches("windows-path",p,msys_re,line)
   }
   if(index(p,"desktop/") || index(p,"downloads/") || index(p,"pictures/"))
      matches("windows-path",p,folder_re,line)
   if(index(p,"/h" "ome/") || index(p,"/u" "sers/"))
      matches("unix-path",p,unix_re,line)
   if(index(p,"/w" "orkspace/"))
      matches("workspace-path",p,ws_re,line)
 }

 if(low ~ /[0-9]\.[0-9]/ && low ~ /[0-9]\.[0-9]+\.[0-9]+\.[0-9]/)
   matches("private-ip",s,"[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+",line)
 if(index(s,"://")) credentials(s,line)

 if(index(low,"cursor.com/" "agents")) add("agent-id",line,"cursor.com/" "agents")
 if(index(low,"bc-")) matches("agent-id",low,agent_re,line)

 if(low ~ /[0-9][0-9]/) {
   matches("photo-name",low,photo_re,line)
   if(index(low,"p") || index(low,"l")) matches("photo-name",low,pan_re,line)
   photo_extensions(low,line)
 }

 if(low ~ hw_re) matches("hardware",low,hw_re,line)
 if(index(low,"hostname") || index(low,"computername") || index(low,"machine_name") || index(low,"machine-name"))
   machine(low,line)

 if(index(s,"gh")) matches("secret",s,tok1,line)
 if(index(s,"github" "_pat_")) matches("secret",s,tok2,line)
 if(index(s,"AK" "IA") || index(s,"AS" "IA")) matches("secret",s,tok3,line)
 if(index(s,"PRIVATE KEY")) matches("secret",s,tok4,line)
 if(index(s,"xox")) matches("secret",s,tok5,line)
 if(index(s,"AI" "za")) matches("secret",s,tok6,line)
 if(index(s,"sk" "-")) skcheck(s,line)
 if(index(low,"secret")) matches("secret",low,aws_re,line)
}

function skcheck(s,line,   rest,off,m) {
 rest=s; off=0
 while(rest!="" && match(rest,re_sk)) {
   m=substr(rest,RSTART,RLENGTH)
   if(!word(ch(s,off+RSTART-1))) add("secret",line,m)
   off+=RSTART+RLENGTH-1
   rest=substr(s,off+1)
 }
}
function machine(low,line,   rest,off,m,v) {
 rest=low; off=0
 while(rest!="" && match(rest,host_re)) {
   m=substr(rest,RSTART,RLENGTH)
   v=m
   sub(/^[^:=]*[:=][ ]*/,"",v)
   gsub(/["']/,"",v)
   if(v !~ /^(localhost|unknown|none|null|hostname|machine|example|generic|runner|redacted|false|true|0|1)$/)
      add("hardware",line,m)
   off+=RSTART+RLENGTH-1
   rest=substr(low,off+1)
 }
}

function record(s,line) {
 globaln++
 print s > textfile
 # Store only changes in object or line mapping; each entry maps global line to id.
 # Compact ranges are written by finish ranges.
 if(!rangestart) {
   rangestart=globaln
   rangeid=curid
   rangeline=line
   rangenext=line
 } else if(rangeid==curid && line==rangenext+1 && line>0 && rangeline>0) {
   rangenext=line
 } else {
   flushrange(globaln-1)
   rangestart=globaln
   rangeid=curid
   rangeline=line
   rangenext=line
 }
 # Filename records are tracked for redaction.
 return globaln
}
function flushrange(endline) {
 if(rangestart) print rangestart TAB endline TAB rangeid TAB rangeline >> (tmp "/map")
 rangestart=0
}

function startobj(   a) {
 objn++
 if(objn>ne) fail("internal error: unexpected object in scan stream")
 curid=objn
 curkind=ekind[objn]
 curpath=epath[objn]
 curoid=eoid[objn]
 curctx=ectx[objn]
 curmode=emode[objn]
 scope=(curkind=="file" ? curpath : "@commit")
 linen=0
 inbody=0
 isbinary=0
 allowline=""
 first=""
 iskindname=0

 if(curkind=="file") {
   iskindname=1
   scope=curpath
   checkname(curpath)
   scanline(curpath,0)
   record(curpath,0)
   iskindname=0
   if(curpath==".privacy-allow") allowline=1
 } else if(curkind=="ref") {
   scope="@commit"
   iskindname=1
   scanline(curpath,0)
   record(curpath,0)
   iskindname=0
 }
}

function content(s,   orig,ctrl) {
 linen++
 orig=s
 if(curkind=="file" && linen==1) {
   if(substr(s,1,4)=="\177ELF" || substr(s,1,4)=="PK\003\004" ||
      substr(s,1,2)=="\037\213" || substr(s,1,6)=="7z\274\257\047\034" ||
      substr(s,1,4)=="\376\355\372\316" || substr(s,1,4)=="\376\355\372\317" ||
      substr(s,1,4)=="\316\372\355\376" || substr(s,1,4)=="\317\372\355\376" ||
      substr(s,1,4)=="\312\376\272\276" || substr(s,1,8)=="!<arch>\n" ||
      s=="!<arch>" || substr(s,1,4)=="\050\265\057\375" ||
      substr(s,1,6)=="\3757zXZ\000" || substr(s,1,3)=="BZh" && length(s)>0 && substr(s,4,1) ~ /[1-9]/ && 0)
      isbinary=1
   if(substr(s,1,8)=="\211PNG\015\012\032\012") isbinary=1
   if(substr(s,1,3)=="\377\330\377") isbinary=1
 }
 if(line_had_nul || (NUL!="" && index(s,NUL))) {
   if(curkind=="file") isbinary=1
   if(NUL!="") gsub(NUL,"",s)
 }
 if(s ~ /[\001-\010\013\016-\037]/) {
   if(curkind=="file") isbinary=1
 }
 sub(/\r$/,"",s)
 if(s ~ /[\001-\010\013\014\016-\037\177]/) gsub(/[\001-\010\013\014\016-\037\177]/," ",s)

 if(curkind=="commit" || curkind=="tag") {
   if(!inbody) {
      if(s=="") {inbody=1; msgline=0; return}
      if(s ~ /^(author|committer|tagger) /) identity(s)
      else if(s ~ /^tag /) scanline(substr(s,5),0)
      return
   }
   msgline++
   scanline(s,msgline)
   record(s,msgline)
   return
 }
 scanline(s,linen)
 record(s,linen)
}

function checkname(path,   low,base,ext,n,parts,dir) {
 low=tolower(path)
 n=split(low,parts,"/")
 base=parts[n]
 ext=""
 if(index(base,".")) {
   ext=base
   sub(/^.*\./,"",ext)
 }
 if(path ~ /[\001-\037\177]/) add("unsafe-name",0,"")
 if(low ~ /(^|\/)__pycache__(\/|$)/ || ext=="pyc" || ext=="pyo")
   add("python-cache",0,"")
 if(has(photoext,ext)) add("raw-file",0,"")
 if(has(binext,ext) || low ~ /\.so\.[0-9]/) isbinary=1

 if(low ~ /(^|\/)bench\/results\//) add("benchmark-result",0,"")

 if(low ~ /^samples\// || low ~ /\/samples\//) {
   if(base!="readme.md" && base!=".gitkeep" && base !~ /\.example\.[a-z0-9]+$/ && base !~ /\.template\.[a-z0-9]+$/)
      add("sample-manifest",0,"")
 } else if(low ~ /(^|\/)bench\/bench-files[^\/]*$/ ||
           low ~ /(^|\/)tests\/truth\/golden\.tsv$/ ||
           (index(base,"manifest") && (base ~ /(sample|photo|corpus|raw)/)) ||
           (low ~ /(^|\/)(corpus|local)\// && base ~ /\.(txt|tsv|csv|json|md)$/)) {
   if(base !~ /\.example\.[a-z0-9]+$/ && base !~ /\.template\.[a-z0-9]+$/)
      add("sample-manifest",0,"")
 }

 if(base==".env" || (base ~ /^\.env\./ && base!=".env.example" && base!=".env.template") ||
    ext=="pem" || ext=="key" || ext=="pfx" || ext=="p12" ||
    base=="id_rsa" || base=="id_ed25519" || base=="id_ecdsa" ||
    base=="replacements-proposed.txt" || base=="message-replacements.txt" ||
    base==".privacy-deny" || base==".privacy-denylist" || ext=="denylist")
      add("secret-file",0,"")
}

function endobj() {
 if(curkind=="file") {
   if(isbinary && !haswin_py) add("binary",0,"")
   if(objsize+0>1048576) add("large-file",0,"")
 }
}

function header(h,   a,n) {
 n=split(h,a," ")
 if(n!=3 || (a[2]!="blob" && a[2]!="commit" && a[2]!="tag")) 
    fail("cannot read a Git object; refusing to pass an incomplete scan")
 objsize=a[3]+0
 startobj()
 remaining=objsize
 if(remaining==0) state=2
 else state=1
}

{
 if(fatal) exit 2
 if(state==0) {header($0); next}
 if(state==2) {
   if(length($0)!=0) fail("internal error: invalid object separator")
   endobj(); state=0; next
 }
 if(state==1) {
   scanline_content=$0
   line_had_nul=0
   if(encoded==1 && index($0,ESC)) {
      scanline_content=decode_encoded($0)
      len=encoded_length
   } else len=length($0)
   if(remaining>len) {
      content(scanline_content)
      remaining-=len+1
      if(remaining==0) state=2
   } else if(remaining==len) {
      content(scanline_content)
      remaining=0
      endobj()
      state=0
   } else fail("internal error: invalid object length")
 }
}

function decode_encoded(s,   parts,n,i,out,code) {
 n=split(s,parts,ESC)
 out=parts[1]
 for(i=2;i<=n;i++) {
   code=substr(parts[i],1,1)
   if(code=="0") line_had_nul=1
   else if(code=="1") out=out ESC
   else fail("internal error: invalid encoded byte")
   out=out substr(parts[i],2)
 }
 encoded_length=length(s)-(n-1)
 return out
}

function setobj(id) {
 curid=id
 curkind=ekind[id]
 curpath=epath[id]
 curoid=eoid[id]
 curctx=ectx[id]
 scope=(curkind=="file" ? curpath : "@commit")
 iskindname=0
 allowline=""
}


END {
 if(fatal) exit 2
 if(state!=0 || objn!=ne) {
   print "privacy_check: incomplete scan stream" > "/dev/stderr"
   exit 2
 }
 close(textfile)
 flushrange(globaln)
 close(tmp "/map")
 save("findings")
}

function save(name,   i,f) {
 f=tmp "/" name
 printf "" > f
 for(i=1;i<=nf;i++) {
   print fid[i] TAB fcat[i] TAB fline[i] > f
 }
 close(f)
 f=tmp "/badpaths"
 printf "" > f
 for(i=1;i<=ne;i++) {
   if(epath[i] in badpath) print i > f
 }
 close(f)
}
LAMARAW_SCAN_AWK
cat > "$TMP/report.awk" <<'LAMARAW_REPORT_AWK'
BEGIN {
 TAB=sprintf("%c",9)
 desc["email"]="email address is not a GitHub noreply address or allowlisted"
 desc["commit-email"]="author, committer, or tagger email is not allowed"
 desc["windows-path"]="Windows user or personal-folder path"
 desc["unix-path"]="Unix or macOS user home path"
 desc["workspace-path"]="local agent workspace path"
 desc["private-ip"]="private IPv4 address"
 desc["ip-port"]="IPv4 address with a port"
 desc["url-credentials"]="URL contains embedded credentials"
 desc["agent-id"]="internal agent link or identifier"
 desc["photo-name"]="camera-style photo file name"
 desc["hardware"]="CPU or machine model identifier"
 desc["secret"]="token or private key"
 desc["private-denylist"]="matches the external private denylist"
 desc["binary"]="binary or executable file"
 desc["python-cache"]="Python bytecode or cache file"
 desc["raw-file"]="RAW image or photo file"
 desc["sample-manifest"]="private sample manifest or sample data list"
 desc["benchmark-result"]="benchmark result file"
 desc["large-file"]="file exceeds 1 MiB"
 desc["secret-file"]="credential or private denylist file"
 desc["unsafe-name"]="file name contains control characters"

 load(tmp "/entries","entries")
 load(tmp "/map","map")
 load(tmp "/findings","findings")
 load(tmp "/badpaths","bad")
 load(tmp "/denyhits","hits")
}
function decode(s,   out,i,c,t) {
 if(!index(s,"%")) return s
 out=""
 for(i=1;i<=length(s);i++) {
  c=substr(s,i,1)
  if(c=="%") {
   t=substr(s,i+1,2)
   if(t=="25"){out=out "%";i+=2;continue}
   if(t=="09" || t=="0A" || t=="0D"){out=out "?";i+=2;continue}
  }
  out=out c
 }
 return out
}
function load(file,type,   line,a,n,id,hit,ln,key) {
 while((n=(getline line < file))>0) {
   split(line,a,TAB)
   if(type=="entries") {
      ne++
      kind[ne]=a[1]; oid[ne]=a[3]; path[ne]=decode(a[5]); ctx[ne]=a[6]
   } else if(type=="map") {
      nm++; ms[nm]=a[1]+0; me[nm]=a[2]+0; mi[nm]=a[3]+0; ml[nm]=a[4]+0
   } else if(type=="findings") {
      nf++; fi[nf]=a[1]+0; fc[nf]=a[2]; fl[nf]=a[3]+0
   } else if(type=="bad") {
      id=line+0; badpath[path[id]]=1
   } else if(type=="hits") {
      hit=line+0
      if(!mapindex) mapindex=1
      while(mapindex<=nm && me[mapindex]<hit) mapindex++
      if(mapindex>nm || ms[mapindex]>hit) {
         print "privacy_check: cannot locate denylist finding" > "/dev/stderr"
         fatal=1; exit 2
      }
      id=mi[mapindex]
      ln=ml[mapindex]+(hit-ms[mapindex])
      if(ml[mapindex]==0) {
         ln=0
         if(kind[id]=="file" || kind[id]=="ref") badpath[path[id]]=1
      }
      key=id SUBSEP ln
      if(!(key in denyseen)) {
        denyseen[key]=1
        nf++; fi[nf]=id; fc[nf]="private-denylist"; fl[nf]=ln
        # identity records and commit messages can share line zero only for metadata
      }
   }
 }
 close(file)
}
END {
 if(fatal) exit 2
 for(i=1;i<=nf;i++) {
   id=fi[i]; cat=fc[i]; ln=fl[i]
   if(kind[id]=="file") {
      p=path[id]
      if(p in badpath) p="[redacted-path-" id "]"
      loc=p ":" ln
   } else if(kind[id]=="ref") {
      loc="[pushed-ref-" id "]:0"
   } else {
      loc=kind[id] " " substr(oid[id],1,12) ":" ln
   }
   suffix=""
   if(ctx[id]!="") {
      if(ctx[id]=="staged") suffix=" (staged index)"
      else suffix=" (history commit " substr(ctx[id],1,12) ")"
   }
   printf "%012d\t%s\n",id,loc ": [" cat "] " desc[cat] suffix > (tmp "/sorted-input")
   counts[cat]++
 }
 close(tmp "/sorted-input")
 for(c in counts) printf "%s\t%d\n",c,counts[c] > (tmp "/summary")
 close(tmp "/summary")
 print nf+0 > (tmp "/count")
 close(tmp "/count")
}
LAMARAW_REPORT_AWK

# The awk shipped with macOS cannot preserve NUL bytes. Escape NUL bytes for
# such implementations while keeping the original stream lengths recoverable.
printf 'a\000b\n' > "$TMP/nul-probe"
nul_probe=$(awk '{ n=sprintf("%c",0); print length($0) ":" length(n) }' "$TMP/nul-probe") \
 || die "cannot check awk binary support"
ENCODED=0
if [ "$nul_probe" != "3:1" ]; then
 od -An -v -tu1 "$TMP/batch" > "$TMP/batch.octal" || die "cannot encode scan stream"
 awk '
 BEGIN {
   esc=sprintf("%c",29)
   for(i=1;i<256;i++) chars[i]=sprintf("%c",i)
   chars[29]=esc "1"
   line=""
 }
 {
   for(i=1;i<=NF;i++) {
     v=$i+0
     if(v==10) { print line; line="" }
     else if(v==0) line=line esc "0"
     else line=line chars[v]
   }
 }
 END { if(length(line)>0) print line }
 ' "$TMP/batch.octal" > "$TMP/batch.encoded" || die "cannot encode scan stream"
 mv "$TMP/batch.encoded" "$TMP/batch" || die "cannot encode scan stream"
 ENCODED=1
fi

awk -v tmp="$TMP" -v entries="$TMP/entries" -v allowfile="$TMP/allow" \
 -v deny="$DENY" -v encoded="$ENCODED" -f "$TMP/scan.awk" "$TMP/batch" || die "scan failed"

if [ "$DENY" -eq 1 ]; then
 grep -a -n -i -F -f "$TMP/deny" "$TMP/text" > "$TMP/denymatches"
 rc=$?
 [ "$rc" -le 1 ] || die "private denylist search failed"
 cut -d: -f1 "$TMP/denymatches" > "$TMP/denyhits" || die "cannot read denylist results"
fi

: > "$TMP/sorted-input"
: > "$TMP/summary"
awk -v tmp="$TMP" -f "$TMP/report.awk" </dev/null || die "cannot produce report"
count=$(cat "$TMP/count")
if [ "$count" -gt 0 ]; then
 if [ "$SUMMARY" -eq 0 ]; then
   LC_ALL=C sort -s -n -k1,1 "$TMP/sorted-input" | cut -f2-
 fi
 printf 'privacy_check: FAILED (%s findings)\n' "$count"
 LC_ALL=C sort "$TMP/summary" | awk -F '\t' '{printf "  %-20s %d\n", $1, $2}'
 exit 1
fi
printf 'privacy_check: OK\n'
exit 0
