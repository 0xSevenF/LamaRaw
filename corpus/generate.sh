#!/usr/bin/env bash
# Rebuild generated TIFF and JPEG test files from the public libtiff images.
# Requires libtiff tools (tiffcp); JPEG variants also require ffmpeg and cjpeg.
set -u
set -o pipefail
HERE=$(cd "$(dirname "$0")" && pwd -P)

usage() {
 cat <<'EOF'
Usage: corpus/generate.sh [destination] [--list FILE] [--results FILE]

Rebuild every reproducible generated variant listed in generate.tsv.
The destination defaults to $LAMARAW_SAMPLES. Download the source images first
with corpus/fetch.sh. --list limits generation to the manifest paths in FILE.
--results writes verification results as TSV (used by fetch.sh).

Reference tools: libtiff 4.7.0 and libjpeg-turbo 2.1.5.
Only output matching the SHA-256 in manifest.tsv is kept.
EOF
}

DEST=${LAMARAW_SAMPLES:-}
LIST=
RESULTS=
while [ "$#" -gt 0 ]; do
 case "$1" in
  -h|--help) usage; exit 0;;
  --list) [ "$#" -ge 2 ] || exit 2; LIST=$2; shift 2;;
  --results) [ "$#" -ge 2 ] || exit 2; RESULTS=$2; shift 2;;
  -*) echo "unknown option: $1" >&2; exit 2;;
  *) DEST=$1; shift;;
 esac
done
[ -n "$DEST" ] && [ -d "$DEST" ] || { echo "error: destination folder does not exist" >&2; exit 2; }
DEST=$(cd "$DEST" && pwd -P) || exit 2

if command -v sha256sum >/dev/null 2>&1; then HASH_TOOL=sha256sum
elif command -v shasum >/dev/null 2>&1; then HASH_TOOL=shasum
else echo "error: sha256sum or shasum is required" >&2; exit 2; fi

hash_of() {
 if [ "$HASH_TOOL" = sha256sum ]; then sha256sum < "$1" | awk '{print $1}'
 else shasum -a 256 < "$1" | awk '{print $1}'; fi
}

TEMP=$(mktemp -d "${TMPDIR:-/tmp}/lamaraw-generate.XXXXXX") || exit 2
trap 'rm -rf "$TEMP"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

awk -F '\t' 'NR>1{sub(/\r$/,"");print $1 "\t" $7}' "$HERE/manifest.tsv" > "$TEMP/hashes"
expected() { awk -F '\t' -v p="$1" '$1==p{print $2;exit}' "$TEMP/hashes"; }

safe() {
 local rest=$1 cur=$DEST part
 case "$rest" in ''|/*|../*|*/../*|*/..) return 1;; esac
 while [ -n "$rest" ]; do
  part=${rest%%/*}; cur="$cur/$part"
  [ ! -L "$cur" ] || return 1
  case "$rest" in */*) rest=${rest#*/};;*) rest=;; esac
 done
}
verify() {
 local p=$1 want
 want=$(expected "$p")
 [ -n "$want" ] && safe "$p" && [ -f "$DEST/$p" ] && [ "$(hash_of "$DEST/$p")" = "$want" ]
}
report() {
 [ -z "$RESULTS" ] || printf '%s\t%s\n' "$1" "$2" >> "$RESULTS"
 case "$1" in
  generated) printf 'GEN      %s\n' "$2";;
  failed) printf 'FAILED   %s: %s\n' "$2" "${3:-generation failed}" >&2;;
 esac
}

FAILED=0
PPM_READY=0
while IFS=$'\t' read -r p kind args inputs; do
 if [ -n "$LIST" ] && ! grep -F -x -q -- "$p" "$LIST"; then continue; fi
 if verify "$p"; then report skipped "$p"; continue; fi
 reason=
 output="$TEMP/output"
 rm -f "$output"
 if ! safe "$p" || ! safe "$p.part"; then reason="unsafe destination path"; fi

 inputs_array=()
 if [ -z "$reason" ]; then
   rest=$inputs
   while [ -n "$rest" ]; do
     input=${rest%%;*}
     if verify "$input"; then inputs_array+=("$DEST/$input")
     else reason="missing or invalid source: $input"; break; fi
     case "$rest" in
       *\;*) rest=${rest#*;};;
       *) rest=;;
     esac
   done
 fi

 if [ -z "$reason" ]; then
   case "$args" in *[!A-Za-z0-9\ :.-]*) reason="invalid generation arguments";; esac
 fi

 if [ -z "$reason" ]; then
   # Arguments are trusted recipe tokens; disable pathname expansion.
   set -f
   # shellcheck disable=SC2206
   argv=($args)
   set +f
   case "$kind" in
    tiff)
      if ! command -v tiffcp >/dev/null 2>&1; then reason="tiffcp (libtiff) is required"
      else
        rm -f "$TEMP/output.tif"
        tiffcp ${argv[@]+"${argv[@]}"} "${inputs_array[@]}" "$TEMP/output.tif" >"$TEMP/log" 2>&1
        status=$?
        if [ -f "$TEMP/output.tif" ]; then mv -f "$TEMP/output.tif" "$output"; fi
        # One intentional negative test is produced with libtiff warnings/errors;
        # acceptance below depends only on the expected bytes.
      fi
      ;;
    jpeg)
      for tool in tiffcp ffmpeg cjpeg; do
        command -v "$tool" >/dev/null 2>&1 || reason="$tool is required to generate JPEG variants"
      done
      if [ -z "$reason" ] && [ "$PPM_READY" -eq 0 ]; then
        if tiffcp -c none "${inputs_array[0]}" "$TEMP/source.tif" >"$TEMP/log" 2>&1 &&
           ffmpeg -hide_banner -loglevel error -y -i "$TEMP/source.tif" -frames:v 1 -pix_fmt rgb24 -f image2 "$TEMP/source.ppm" >"$TEMP/log" 2>&1; then
          PPM_READY=1
        else reason="could not convert the libtiff source to PPM"; fi
      fi
      if [ -z "$reason" ]; then
        cjpeg "${argv[@]}" -outfile "$output" "$TEMP/source.ppm" >"$TEMP/log" 2>&1 || reason="cjpeg failed"
      fi
      ;;
    *) reason="unknown generation kind: $kind";;
   esac
 fi

 if [ -z "$reason" ]; then
   if [ -f "$output" ] && [ "$(hash_of "$output")" = "$(expected "$p")" ]; then
     if mkdir -p "$(dirname "$DEST/$p")" && cp "$output" "$DEST/$p.part" && mv -f "$DEST/$p.part" "$DEST/$p"; then
       report generated "$p"
       continue
     fi
     reason="could not save generated file"
   else
     reason="generated file differs from the manifest; use libtiff 4.7.0 and libjpeg-turbo 2.1.5"
   fi
 fi
 FAILED=1
 report failed "$p" "$reason"
done < <(tail -n +2 "$HERE/generate.tsv" | tr -d '\r')

exit "$FAILED"
