#!/bin/sh
# Install a Griddler release on your MPC in one go (run on your Mac, in the folder that holds SEQ-Griddler-x.y.z):
#   sh push-to-mpc.sh SEQ-Griddler-1.0.3            (uses 192.168.2.29)
#   sh push-to-mpc.sh SEQ-Griddler-1.0.3 192.168.2.50
# It copies the folder, runs install.sh, and writes plugin.json (which the installer does not create), then you restart the MPC.
set -e
DIR="${1:?usage: sh push-to-mpc.sh SEQ-Griddler-x.y.z [mpc-ip]}"; IP="${2:-192.168.2.29}"
DIR="${DIR%/}"; NAME="$(basename "$DIR")"; VER="${NAME##*-}"
CARD="/media/F7F7-3A3B/VST2 Plugins"; DEST="$CARD/Acid Island - VST - [SEQ] Griddler"
echo "Copying $NAME to $IP ..."
scp -r "$DIR" "root@$IP:/tmp/"
echo "Installing ..."
ssh "root@$IP" "sh '/tmp/$NAME/install.sh' -t '$CARD'"
echo "Writing plugin.json (version $VER) ..."
ssh "root@$IP" "cat > '$DEST/plugin.json'" <<JSON
{
  "name": "[SEQ] Griddler",
  "manufacturer": "Acid Island",
  "uid": "0x41496764",
  "format": "vst2",
  "kind": "instrument",
  "version": "$VER",
  "category": "Synth",
  "numInputs": 0,
  "numOutputs": 2,
  "file32": "griddler.so"
}
JSON
ssh "root@$IP" "ls '$DEST'"
echo "Done. Restart the MPC, then open Griddler from External Plugins."
