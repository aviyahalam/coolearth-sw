#!/bin/bash
# Run from the repo after git clone or git pull. Safe to re-run.
set -e
REPO="$(cd "$(dirname "$0")" && pwd)"
OSK="$HOME/OpenSatKit-master"

link() {  # link <path in repo> <path in OSK>
  src="$REPO/$1"; dst="$OSK/$2"
  [ -L "$dst" ] && return 0
  [ -e "$dst" ] && mv "$dst" "$dst.orig"
  ln -s "$src" "$dst"
  echo "linked $2"
}

# --- links: add one line per new app or COSMOS target ---
link example cfs/apps/example
link EXAMPLE_target cosmos/config/targets/EXAMPLE
link cosmos_tools/example_tbl.txt cosmos/config/tools/table_manager/example_tbl.txt

# --- build: add the app to both target app lists ---
TC="$OSK/cfs/osk_defs/targets.cmake"
for app in example; do
  for n in 1 2; do
    if ! grep -Eq "^SET\(TGT${n}_APPLIST .*\b${app}\b" "$TC"; then
      sed -i -E "s/^(SET\(TGT${n}_APPLIST .*)\)/\1 ${app})/" "$TC"
      echo "added $app to TGT${n}_APPLIST"
    fi
  done
done

# --- startup: start the app at boot (cfsat) ---
# cFE stops parsing the startup script at the first line starting with '!',
# so the EXAMPLE line must come before it.
LINE="CFE_APP, /cf/example.so,      EXAMPLE_AppMain,     EXAMPLE,       90,   16384, 0x0, 0;"

patch_startup() {
  local scr="$1" n cnt line first
  [ -f "$scr" ] || return 0
  cp -n "$scr" "$scr.orig"
  sed -i '/^CFE_APP, *\/cf\/example\.so/d' "$scr"
  n=$(grep -n '^!' "$scr" | head -1 | cut -d: -f1)
  if [ -n "$n" ]; then
    sed -i "${n}i $LINE" "$scr"
  else
    echo "$LINE" >> "$scr"
  fi
  cnt=$(grep -c '^CFE_APP, */cf/example\.so' "$scr")
  line=$(grep -n '^CFE_APP, */cf/example\.so' "$scr" | head -1 | cut -d: -f1)
  first=$(grep -n '^!' "$scr" | head -1 | cut -d: -f1)
  if [ "$cnt" -ne 1 ] || { [ -n "$first" ] && [ "$line" -ge "$first" ]; }; then
    echo "ERROR: EXAMPLE startup line wrong in $scr" >&2
    exit 1
  fi
  echo "startup script OK: $scr"
}

[ -f "$OSK/cfs/osk_defs/cfsat_cfe_es_startup.scr" ] || { echo "missing source startup script" >&2; exit 1; }
patch_startup "$OSK/cfs/osk_defs/cfsat_cfe_es_startup.scr"
patch_startup "$OSK/cfs/build/exe/cfsat/cf/cfe_es_startup.scr"

# --- server: route EXAMPLE commands and telemetry ---
SRV="$OSK/cosmos/config/tools/cmd_tlm_server/cmd_tlm_server.txt"
if ! grep -Eq "^[[:space:]]*TARGET[[:space:]]+EXAMPLE\b" "$SRV"; then
  if grep -q "#</cfs_kit>" "$SRV"; then
    sed -i "/#<\/cfs_kit>/i \\  TARGET  EXAMPLE\n" "$SRV"
  else
    echo "  TARGET  EXAMPLE" >> "$SRV"
  fi
  echo "added TARGET EXAMPLE to cmd_tlm_server.txt"
fi

echo "done. Fully restart COSMOS."
