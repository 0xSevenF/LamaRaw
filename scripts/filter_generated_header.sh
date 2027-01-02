#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Remove only the three private burst-frame C roots auto-declared by Blood.
# Stable include/lamaraw.h is the supported public header.
set -eu
filter_header() {
    header=$1
    [ -s "$header" ] || { echo 'Missing generated header' >&2; return 1; }
    # awk would add a terminal LF if absent. Fail closed instead of changing
    # any non-target bytes. Blood emits LF-terminated generated text.
    last=$(tail -c 1 "$header" | od -An -tu1 | tr -d '[:space:]')
    [ "$last" = 10 ] || { echo 'Generated header lacks final LF' >&2; return 1; }
    tmp=$(mktemp "${header}.filter.XXXXXX")
    if ! LC_ALL=C awk '
        /^extern int32_t lamaraw_cr3_frame_shape_borrow_internal\(.*\);\r?$/ { shape++; next }
        /^extern int32_t lamaraw_cr3_frame_decode_borrow_internal\(.*\);\r?$/ { decode++; next }
        /^extern int32_t lamaraw_cr3_frame_calibration_borrow_internal\(.*\);\r?$/ { calibration++; next }
        /lamaraw_cr3_frame_(shape|decode|calibration)_borrow_internal([^A-Za-z0-9_]|$)/ { bad=1 }
        { print }
        END { if (shape!=1 || decode!=1 || calibration!=1 || bad) exit 1 }
    ' "$header" > "$tmp"; then
        rm -f "$tmp"
        echo 'Unexpected internal CR3 frame declarations in generated header' >&2
        return 1
    fi
    chmod 644 "$tmp"
    mv "$tmp" "$header"
}
self_test() {
    dir=$(mktemp -d)
    trap 'rm -rf "$dir"' EXIT HUP INT TERM
    shape='extern int32_t lamaraw_cr3_frame_shape_borrow_internal(const uint8_t *p);'
    decode='extern int32_t lamaraw_cr3_frame_decode_borrow_internal(const uint8_t *p);'
    calibration='extern int32_t lamaraw_cr3_frame_calibration_borrow_internal(const uint8_t *p);'
    stable='extern int32_t lamaraw_cr3_memory_frame_info_v1(const uint8_t *p);'
    similar='extern int32_t lamaraw_cr3_frame_shape_borrow_internal_extra(void);'
    printf '/* header */\r\n%s\r\n%s\r\n  \r\n%s\r\n%s\r\n%s\r\n' "$shape" "$stable" "$decode" "$calibration" "$similar" > "$dir/in"
    printf '/* header */\r\n%s\r\n  \r\n%s\r\n' "$stable" "$similar" > "$dir/expected"
    cp "$dir/in" "$dir/orig"; filter_header "$dir/in"; cmp "$dir/in" "$dir/expected"
    cp "$dir/orig" "$dir/bad"; printf '%s\r\n' "$shape" >> "$dir/bad"; cp "$dir/bad" "$dir/unchanged"
    if filter_header "$dir/bad" 2>/dev/null; then echo 'Duplicate accepted' >&2; return 1; fi
    cmp "$dir/bad" "$dir/unchanged"
    printf '%s\n' "$stable" > "$dir/bad"; cp "$dir/bad" "$dir/unchanged"
    if filter_header "$dir/bad" 2>/dev/null; then echo 'Unrelated header accepted' >&2; return 1; fi
    cmp "$dir/bad" "$dir/unchanged"
    echo 'Generated-header filter self-test OK'
}
[ "$#" = 1 ] || { echo 'usage: filter_generated_header.sh HEADER|--self-test' >&2; exit 2; }
if [ "$1" = --self-test ]; then self_test; else filter_header "$1"; fi
