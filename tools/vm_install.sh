#!/bin/bash
# Run on the OSK VM from inside the repo. Installs ONLY the COSMOS target:
# the flight code is cFE 7 and must not be linked into the VM's cFS (cFE 6).
set -e
REPO="$(cd "$(dirname "$0")/.." && pwd)"
COSMOS="$HOME/OpenSatKit-master/cosmos"
SRV="$COSMOS/config/tools/cmd_tlm_server/cmd_tlm_server.txt"

ln -sfn "$REPO/COOLEARTH_target" "$COSMOS/config/targets/COOLEARTH"
if ! grep -Eq "^[[:space:]]*TARGET[[:space:]]+COOLEARTH\b" "$SRV"; then
  grep -q "#</cfs_kit>" "$SRV" || { echo "ERROR: #</cfs_kit> not found in $SRV" >&2; exit 1; }
  cp -n "$SRV" "$SRV.pre_coolearth"
  sed -i "/#<\/cfs_kit>/i \\  TARGET COOLEARTH" "$SRV"
fi
rm -f "$COSMOS"/outputs/tmp/marshal*
grep -n "TARGET COOLEARTH" "$SRV"
grep -n "^ *ID *=" "$COSMOS/lib/hw_target.rb"
echo "Done. hw_target ID above must be PISAT_CAELUM. Restart COSMOS."
