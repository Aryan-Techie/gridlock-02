#!/bin/bash
# malioc_get.sh [folder]: fetches Arm's offline compiler for Mali chips, malioc, from Arm's own site into a folder (work/malioc). It is a part of Arm Performance Studio, a large package of
# which one folder is kept; free of charge, under Arm's licence: https://developer.arm.com/documentation/109779/latest/. For Linux on a PC; tools/shaders/malioc.py uses it.
# The newest version that is there wins. Which one that was stands in the file "version" beside it. If there was none, this says what the site answered and ends with 3.
D="${1:-work/malioc}"; S="${SITE:-https://artifacts.tools.arm.com/arm-performance-studio}"; said=
[ ! -x "$D/malioc" ] || { cat "$D/version"; exit 0; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
for v in ${VERSIONS:-2026.7 2026.6 2026.5 2026.4 2026.3 2026.2 2026.1 2026.0 2025.6 2025.5 2025.4 2025.3 2025.2 2025.1 2025.0 2024.6 2024.5 2024.4 2024.3 2024.2}; do
  for name in "Arm_Performance_Studio_${v}_linux_x86-64.tgz" "Arm_Performance_Studio_${v}_linux.tgz"; do
    if curl -fsSL --connect-timeout 20 --max-time 1200 -o "$T/a.tgz" "$S/$v/$name" 2> "$T/why"; then
      mkdir -p "$T/a"; tar -xzf "$T/a.tgz" -C "$T/a" --wildcards '*mali_offline_compiler/*' '*license_terms/*' 2> "$T/why"  # the licence goes with it
      M=$(find "$T/a" -path '*mali_offline_compiler/malioc' | head -1); L=$(find "$T/a" -type d -name license_terms | head -1)
      if [ -n "$M" ]; then
        mkdir -p "$D"; cp -a "$(dirname "$M")/." "$D/"; [ -z "$L" ] || cp -a "$L" "$D/"
        echo "$("$D/malioc" --version 2>&1 | grep -m1 .) from $name, $(stat -c %s "$T/a.tgz") bytes, sha256 $(sha256sum "$T/a.tgz" | cut -c1-64)" > "$D/version"
        cat "$D/version"; exit 0
      fi
    fi
    said="$said $name: $(head -c 120 "$T/why" | tr '\n' ' ');"
  done
done
echo "malioc: no package of Arm Performance Studio could be had from $S.$said"; exit 3
