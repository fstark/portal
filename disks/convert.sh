#!/bin/sh
# The Portal disk images (images/), from the HxC dumps (dumps/), by hxcfe
# (HxCFloppyEmulator's command-line tool, built from its sources).
#
#   disks/convert.sh
#
# HXC: the folder of hxcfe and its libraries (default
# ~/Development/HxCFloppyEmulator/build).
set -e
here=$(cd "$(dirname "$0")" && pwd)
HXC=${HXC:-$HOME/Development/HxCFloppyEmulator/build}
for dump in "$here"/dumps/*.afi; do
    name=$(basename "$dump" .afi)
    DYLD_LIBRARY_PATH=$HXC LD_LIBRARY_PATH=$HXC "$HXC/hxcfe" \
        -finput:"$dump" -conv:RAW_LOADER -foutput:"$here/images/$name.img" > /dev/null
    echo "$name.img: $(wc -c < "$here/images/$name.img" | tr -d ' ') bytes"
done
