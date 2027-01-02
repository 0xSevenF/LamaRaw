#!/usr/bin/env bash
# Download and verify the LamaRaw public test corpus. See docs/TEST_DATA.md.
set -u
set -o pipefail

HERE=$(cd "$(dirname "$0")" && pwd -P)
MANIFEST="$HERE/manifest.tsv"

usage() {
  cat <<'EOF'
Usage: corpus/fetch.sh [options] [destination]

Download LamaRaw test images from their original public sources.
Destination: the given folder, otherwise $LAMARAW_SAMPLES.

Options:
  -o, --output DIR       Destination folder (overrides LAMARAW_SAMPLES)
  -j, --jobs N           Parallel downloads (default: 4)
      --tier T           ci, standard (default), or full
      --format LIST      Comma-separated formats, e.g. arw,nef
      --make LIST        Comma-separated makes, e.g. Sony,Nikon (case-insensitive)
      --retries N        Download attempts per file (default: 5)
  -n, --dry-run          Show the selection and its size without downloading
  -h, --help             Show this help
EOF
}

die() { printf 'error: %s\n' "$*" >&2; exit 2; }

TIER=standard
FORMATS=
MAKES=
JOBS=4
RETRIES=5
DEST=
DRY=0

need() { [ "$#" -ge 2 ] && [ -n "$2" ] || die "missing value for $1"; }

while [ "$#" -gt 0 ]; do
  case "$1" in
    -h|--help) usage; exit 0;;
    -j|--jobs) need "$@"; JOBS=$2; shift 2;;
    -j*) JOBS=${1#-j}; shift;;
    --jobs=*) JOBS=${1#*=}; shift;;
    -o|--output) need "$@"; [ -z "$DEST" ] || die "more than one destination"; DEST=$2; shift 2;;
    --output=*) [ -z "$DEST" ] || die "more than one destination"; DEST=${1#*=}; shift;;
    --tier) need "$@"; TIER=$2; shift 2;;
    --tier=*) TIER=${1#*=}; shift;;
    --format) need "$@"; FORMATS=$2; shift 2;;
    --format=*) FORMATS=${1#*=}; shift;;
    --make) need "$@"; MAKES=$2; shift 2;;
    --make=*) MAKES=${1#*=}; shift;;
    --retries) need "$@"; RETRIES=$2; shift 2;;
    -n|--dry-run) DRY=1; shift;;
    --) shift; [ "$#" -eq 1 ] || die "expected one destination after --"; [ -z "$DEST" ] || die "more than one destination"; DEST=$1; shift;;
    -*) die "unknown option: $1";;
    *) [ -z "$DEST" ] || die "more than one destination"; DEST=$1; shift;;
  esac
done

case "$TIER" in ci|standard|full) ;; *) die "tier must be ci, standard or full";; esac
case "$JOBS" in ''|*[!0-9]*|0*) die "-j must be a positive integer";; esac
[ "$JOBS" -le 64 ] || die "-j must be at most 64"
case "$RETRIES" in ''|*[!0-9]*|0*) die "--retries must be a positive integer";; esac

for tool in curl awk tar wc; do command -v "$tool" >/dev/null 2>&1 || die "required command not found: $tool"; done
if command -v sha256sum >/dev/null 2>&1; then HASH_TOOL=sha256sum
elif command -v shasum >/dev/null 2>&1; then HASH_TOOL=shasum
else die "sha256sum or shasum is required"; fi

TEMP=$(mktemp -d "${TMPDIR:-/tmp}/lamaraw-fetch.XXXXXX") || exit 2
cleanup() {
  # Stop workers and their children on interruption.
  if [ "${INTERRUPTED:-0}" = 1 ]; then
    pkill -TERM -P $$ 2>/dev/null || true
    kill $(jobs -p) 2>/dev/null || true
    wait 2>/dev/null || true
  fi
  rm -rf "$TEMP"
}
trap cleanup EXIT
trap 'INTERRUPTED=1; exit 130' INT
trap 'INTERRUPTED=1; exit 143' TERM

[ -f "$MANIFEST" ] || die "manifest not found"
[ -f "$HERE/tiers/$TIER.txt" ] || die "tier definition not found: $TIER"

# Normalized job records use "-" for empty fields because tab is whitespace to read.
mkdir -p "$TEMP/jobs" "$TEMP/results" "$TEMP/gen"
LC_ALL=C awk -F '\t' -v OFS='\t' -v tierfile="$HERE/tiers/$TIER.txt" \
  -v formats="$FORMATS" -v makes="$MAKES" '
function fail(msg) { print "error: " msg > "/dev/stderr"; failed=1; exit 2 }
function norm(s,   a,n,i,out) {
  s=tolower(s); n=split(s,a,",");
  for(i=1;i<=n;i++){gsub(/^[ \t]+|[ \t]+$/,"",a[i]); if(a[i]=="")fail("empty filter value"); gsub(/^\./,"",a[i]);}
  delete FILTER_TMP;
  return n
}
BEGIN {
  if(formats!=""){n=split(tolower(formats),a,",");for(i=1;i<=n;i++){v=a[i];gsub(/^[ \t]+|[ \t]+$/,"",v);sub(/^\./,"",v);if(v=="")fail("empty format");hf[v]=1;}}
  if(makes!=""){n=split(tolower(makes),a,",");for(i=1;i<=n;i++){v=a[i];gsub(/^[ \t]+|[ \t]+$/,"",v);if(v=="")fail("empty make");hm[v]=1;}}
}
FILENAME==tierfile {
  sub(/\r$/,""); if($0!="" && substr($0,1,1)!="#") want[$0]=1;
  next
}
FNR==1 {
  sub(/\r$/,""); for(i=1;i<=NF;i++)c[$i]=i;
  split("path format make model size_bytes sha256 license source_url fetch_kind archive_member derived_from",required," ");
  for(i in required)if(!(required[i] in c))fail("manifest is missing column " required[i]);
  next
}
{
  sub(/\r$/,"");
  p=$(c["path"]);
  if(p=="" || p ~ /^\// || p ~ /^[A-Za-z]:/ || index(p,"\\") || p ~ /(^|\/)\.\.?($|\/)/ || p ~ /\/\// || p ~ /\/$/)fail("unsafe path in manifest: " p);
  if(p in indexp)fail("duplicate path in manifest: " p);
  count++; indexp[p]=count; paths[count]=p;
  f=$(c["format"]); mk=$(c["make"]);
  size=$(c["size_bytes"]); sha=$(c["sha256"]); u=$(c["source_url"]);
  kind=$(c["fetch_kind"]); member=$(c["archive_member"]); dep=$(c["derived_from"]);
  if(size !~ /^[0-9]+$/ || sha !~ /^[0-9a-f]+$/ || length(sha)!=64)fail("invalid size or hash: " p);
  canon_supplement=($(c["license"])=="CC0 1.0" && kind=="direct" && u ~ /^https:\/\/raw\.githubusercontent\.com\/WeTransfer\/format_parser\/c8c8661041c9e0698d0d2acc6516d87707844fa7\/spec\/fixtures\/CR3\/Canon%20EOS%20R(10|5|7)%20%28(CRAW|RAW)%29\.CR3$/);
  canon_g10=($(c["license"])=="CC0 1.0" && kind=="direct" && mk=="Canon" && f=="cr2" && $(c["model"])=="PowerShot G10" && size=="20092969" && sha=="207717b321988279062a6623c8f6de53645130755eb3ee77ccb241f06f82138c" && u=="https://raw.githubusercontent.com/YeomanYe/pixwarp/b32a8c5f0aaeecea023ecd9358f93f285abb0212/public/samples/raw/canon-powershot-g10-4416x3312.cr2");
  if(u !~ /^https:\/\/(rawdb\.dnglab\.org|download\.osgeo\.org\/libtiff|www\.ijg\.org|gitlab\.com\/libtiff\/libtiff|raw\.githubusercontent\.com\/libjpeg-turbo\/libjpeg-turbo|upload\.wikimedia\.org\/wikipedia\/commons)\// && !canon_supplement && !canon_g10)fail("source is not an approved public source: " p);
  if(kind!="direct" && kind!="archive" && kind!="generated" && kind!="optional")fail("invalid fetch kind: " p);
  if(kind=="archive" && (member=="" || member ~ /^\// || member ~ /(^|\/)\.\.($|\/)/))fail("unsafe archive member: " p);
  if(member=="")member="-"; if(dep=="")dep="-";
  record[p]=p OFS size OFS sha OFS u OFS kind OFS member OFS dep;
  bytes[p]=size; kinds[p]=kind; deps[p]=dep;
  if((p in want) && (formats=="" || (tolower(f) in hf)) && (makes=="" || (tolower(mk) in hm))) select[p]=1;
}
END {
  if(failed)exit 2;
  for(p in want)if(!(p in indexp))fail("tier refers to an unknown path: " p);
  for(p in select)if(kinds[p]=="generated"){
    n=split(deps[p],d,";");
    for(i=1;i<=n;i++){if(!(d[i] in indexp))fail("missing dependency for " p); included[d[i]]=1;}
  }
  for(p in select)included[p]=1;
  for(i=1;i<=count;i++)if(paths[i] in included)print record[paths[i]];
}' "$HERE/tiers/$TIER.txt" "$MANIFEST" > "$TEMP/selected" || exit 2

[ -s "$TEMP/selected" ] || die "no files match the selection"
awk -F '\t' '{n++; b+=$2; if($5=="optional")o++} END{printf "Selected %d files, %.0f bytes (%.1f MB); %d optional unavailable files.\n",n,b,b/1000000,o}' "$TEMP/selected"
if [ "$DRY" = 1 ]; then
  cut -f1,2,5 "$TEMP/selected"
  exit 0
fi

if [ -z "$DEST" ]; then DEST=${LAMARAW_SAMPLES:-}; fi
[ -n "$DEST" ] || die "set LAMARAW_SAMPLES or pass a destination folder"
mkdir -p "$DEST" || die "cannot create destination"
DEST=$(cd "$DEST" && pwd -P) || exit 2

REPO=$(cd "$HERE/.." && pwd -P)
if [ -e "$REPO/.git" ] || [ -d "$REPO/.git" ]; then
  case "$DEST/" in "$REPO/"*) die "destination is inside the repository; choose a folder outside it";; esac
fi
# Also refuse destinations in any other Git working tree.
if command -v git >/dev/null 2>&1; then
  if git -C "$DEST" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    die "destination is inside a Git working tree; choose a folder outside it"
  fi
fi

CACHE="$DEST/.lamaraw-downloads"
[ ! -L "$CACHE" ] || die "download cache is a symbolic link"
mkdir -p "$CACHE" || exit 2
LOCK="$CACHE/lock"
mkdir "$LOCK" 2>/dev/null || die "another fetch is using this destination (if none is running, remove .lamaraw-downloads/lock)"
trap 'cleanup; rmdir "$LOCK" 2>/dev/null || true; rmdir "$CACHE" 2>/dev/null || true' EXIT

hash_of() {
  if [ "$HASH_TOOL" = sha256sum ]; then sha256sum < "$1" | awk '{print $1}'
  else shasum -a 256 < "$1" | awk '{print $1}'; fi
}
size_of() { wc -c < "$1" | tr -d '[:space:]'; }
valid() {
  local file=$1 size=$2 sha=$3
  [ -f "$file" ] && [ ! -L "$file" ] || return 1
  if [ "$size" != "-" ]; then [ "$(size_of "$file")" = "$size" ] || return 1; fi
  [ "$(hash_of "$file")" = "$sha" ]
}

safe_path() {
  local rel=$1 rest=$1 cur=$DEST part
  while [ -n "$rest" ]; do
    part=${rest%%/*}
    cur="$cur/$part"
    if [ -L "$cur" ]; then printf 'FAILED symbolic link in destination: %s\n' "$rel" >&2; return 1; fi
    case "$rest" in */*) rest=${rest#*/};; *) rest=;; esac
  done
  [ ! -L "$DEST/$rel.part" ] || return 1
}

# Download to $4; leave partial data in place if interrupted.
download() {
  local url=$1 size=$2 sha=$3 part=$4 label=$5
  local attempt=0 rc=0 code=0 len=0 delay retry after
  local headers="$TEMP/headers.$label"
  while [ "$attempt" -lt "$RETRIES" ]; do
    attempt=$((attempt+1))
    if [ -f "$part" ]; then
      len=$(size_of "$part")
      if [ "$size" != "-" ] && [ "$len" -ge "$size" ]; then
        if valid "$part" "$size" "$sha"; then return 0; fi
        rm -f "$part"
      fi
    fi
    local -a resume=()
    if [ -s "$part" ]; then resume=(-C -); fi
    : > "$headers"
    rc=0
    code=$(curl -q --silent --show-error --location --fail --globoff \
      --proto '=https' --proto-redir '=https' --max-redirs 10 \
      --user-agent 'LamaRawCorpus/1.0 (decoder test corpus)' \
      --connect-timeout 30 --speed-limit 1024 --speed-time 120 \
      ${resume[@]+"${resume[@]}"} \
      --dump-header "$headers" --output "$part" --write-out '%{http_code}' \
      "$url") || rc=$?

    if [ "$rc" -eq 0 ]; then
      if valid "$part" "$size" "$sha"; then return 0; fi
      printf 'Checksum or size mismatch for %s (attempt %d/%d)\n' "$url" "$attempt" "$RETRIES" >&2
      rm -f "$part"
    else
      if [ "$code" = 404 ] || [ "$code" = 410 ]; then
        printf 'HTTP %s: %s\n' "$code" "$url" >&2
        return 1
      fi
      if [ "$rc" -eq 33 ] || [ "$rc" -eq 36 ] || [ "$code" = 416 ]; then
        if [ -f "$part" ] && valid "$part" "$size" "$sha"; then return 0; fi
        rm -f "$part"
      fi
      printf 'Download failed (curl %d, HTTP %s): %s (attempt %d/%d)\n' "$rc" "$code" "$url" "$attempt" "$RETRIES" >&2
    fi
    if [ "$attempt" -lt "$RETRIES" ]; then
      delay=$((2 * (1 << (attempt > 5 ? 4 : attempt-1))))
      after=$(awk 'tolower($1)=="retry-after:"{gsub(/\r/,"",$2); if($2 ~ /^[0-9]+$/)v=$2+0} END{if(v!="")print v}' "$headers")
      if [ -n "$after" ]; then
        [ "$after" -le 120 ] || after=120
        [ "$after" -le "$delay" ] || delay=$after
      fi
      sleep "$delay"
    fi
  done
  return 1
}

# Each archive is handled by one job, so it is downloaded only once.
archive_id() {
  case "$1" in
    https://download.osgeo.org/libtiff/pics-3.8.0.tar.gz) echo libtiff-pics;;
    https://www.ijg.org/files/jpegsrc.v9f.tar.gz) echo ijg;;
    *) return 1;;
  esac
}
archive_sha() {
  case "$1" in
    libtiff-pics) echo e0e34732b61e1ce49eff2c7a079994c856d2a5f772f5228c84678272bc6829a9;;
    ijg) echo 04705c110cb2469caa79fb71fba3d7bf834914706e9641a4589485c1f832565b;;
  esac
}

result() { printf '%s\n' "$2" > "$TEMP/results/$1"; }

existing() {
  local id=$1 p=$2 size=$3 sha=$4
  local file="$DEST/$p"
  safe_path "$p" || { result "$id" failed; return 0; }
  if [ -e "$file" ]; then
    if valid "$file" "$size" "$sha"; then
      result "$id" skipped
      rm -f "$file.part"
      return 0
    fi
    printf 'Existing file is invalid; replacing after verification: %s\n' "$p" >&2
  fi
  return 1
}

prepare() {
  local p=$1
  mkdir -p "$(dirname "$DEST/$p")"
}

work_direct() {
  local id=$1 p size sha url kind member dep
  IFS=$'\t' read -r p size sha url kind member dep < "$TEMP/jobs/$id"
  existing "$id" "$p" "$size" "$sha" && return 0
  prepare "$p" || { result "$id" failed; return 0; }
  if download "$url" "$size" "$sha" "$DEST/$p.part" "$id" && mv -f "$DEST/$p.part" "$DEST/$p"; then
    printf 'OK       %s\n' "$p"
    result "$id" downloaded
  else
    printf 'FAILED   %s\n' "$p" >&2
    result "$id" failed
  fi
}

work_archive() {
  local aid=$1 ids id p size sha url kind member dep archive ok=0
  ids="$TEMP/archive-$aid"
  while IFS= read -r id; do
    IFS=$'\t' read -r p size sha url kind member dep < "$TEMP/jobs/$id"
    existing "$id" "$p" "$size" "$sha" && continue
    if [ "$ok" -eq 0 ]; then
      archive="$CACHE/$aid.tar.gz"
      if [ -L "$archive" ] || [ -L "$archive.part" ]; then ok=-1
      elif [ -f "$archive" ] && valid "$archive" - "$(archive_sha "$aid")"; then ok=1
      elif download "$url" - "$(archive_sha "$aid")" "$archive.part" "$aid" && mv -f "$archive.part" "$archive"; then ok=1
      else ok=-1; fi
    fi
    if [ "$ok" -eq 1 ] && prepare "$p"; then
      rm -f "$DEST/$p.part"
      if tar -xOzf "$CACHE/$aid.tar.gz" "$member" > "$DEST/$p.part" &&
         valid "$DEST/$p.part" "$size" "$sha" &&
         mv -f "$DEST/$p.part" "$DEST/$p"; then
        printf 'OK       %s\n' "$p"
        result "$id" downloaded
        continue
      fi
      rm -f "$DEST/$p.part"
    fi
    printf 'FAILED   %s\n' "$p" >&2
    result "$id" failed
  done < "$ids"
  rm -f "$CACHE/$aid.tar.gz"
  return 0
}

id=0
while IFS=$'\t' read -r p size sha url kind member dep; do
  id=$((id+1))
  n=$(printf '%05d' "$id")
  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$p" "$size" "$sha" "$url" "$kind" "$member" "$dep" > "$TEMP/jobs/$n"
  case "$kind" in
    direct) printf 'direct\t%s\n' "$n" >> "$TEMP/queue";;
    archive)
      aid=$(archive_id "$url") || die "unknown archive"
      if [ ! -f "$TEMP/archive-$aid" ]; then printf 'archive\t%s\n' "$aid" >> "$TEMP/queue"; fi
      printf '%s\n' "$n" >> "$TEMP/archive-$aid"
      ;;
    generated) printf '%s\n' "$n" >> "$TEMP/generate-list"
      printf '%s\n' "$p" >> "$TEMP/generate-paths";;
    optional)
      if existing "$n" "$p" "$size" "$sha"; then :
      else
        printf 'OPTIONAL unavailable: %s (no reproducible generation recipe is known)\n' "$p" >&2
        result "$n" optional
      fi
      ;;
  esac
done < "$TEMP/selected"

touch "$TEMP/queue"
while IFS=$'\t' read -r kind val; do
  while :; do
    active=$(jobs -rp | wc -l | tr -d '[:space:]')
    [ "$active" -lt "$JOBS" ] && break
    sleep 0.1
  done
  case "$kind" in
    direct) work_direct "$val" & ;;
    archive) work_archive "$val" & ;;
  esac
done < "$TEMP/queue"

# Poll until all downloads finish, so interrupt traps are processed promptly.
while [ -n "$(jobs -rp)" ]; do sleep 0.2; done
wait || true

if [ -s "$TEMP/generate-list" ]; then
  touch "$TEMP/generated-results"
  bash "$HERE/generate.sh" "$DEST" --list "$TEMP/generate-paths" --results "$TEMP/generated-results" || true
  while IFS= read -r n; do
    IFS=$'\t' read -r p size sha url kind member dep < "$TEMP/jobs/$n"
    st=$(awk -F '\t' -v p="$p" '$2==p{print $1; exit}' "$TEMP/generated-results")
    [ -n "$st" ] || st=failed
    result "$n" "$st"
  done < "$TEMP/generate-list"
fi

cat "$TEMP/results/"* > "$TEMP/all-results" 2>/dev/null || true
awk -v expected="$id" '
{c[$1]++}
END{
 missing=expected-(c["downloaded"]+c["generated"]+c["skipped"]+c["optional"]+c["failed"]);
 printf "Done: %d downloaded, %d generated, %d already verified, %d optional unavailable, %d failed.\n",c["downloaded"],c["generated"],c["skipped"],c["optional"],c["failed"]+missing;
 exit(c["failed"]+missing > 0 ? 1 : 0)
}' "$TEMP/all-results"
