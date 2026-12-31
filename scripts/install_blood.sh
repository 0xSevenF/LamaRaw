#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Install Blood 0.0.28 with the official installer. Used by local setup.
set -eu
VER="${BLOOD_VERSION:-0.0.28}"
if command -v blood >/dev/null 2>&1; then
  current=$(blood --version 2>/dev/null | awk '{print $2}')
  if [ "$current" = "$VER" ]; then
    echo "blood $VER already on PATH"
    blood --version
    exit 0
  fi
fi
curl -fsSL https://blood-lang.org/install.sh -o /tmp/blood-install.sh
sh /tmp/blood-install.sh --version "$VER"
export PATH="$HOME/.blood/bin:$PATH"
blood --version
