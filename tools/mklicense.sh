#!/bin/sh
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: CC0-1.0
#
# Writes metadata/LICENSE, the licence file that goes into the app store with
# the binary: DXX-Rebirth's COPYING.txt (the root LICENSE), then the full
# text of every licence of a part of the binary (LICENSES/*.txt), and the
# notice of the motion sensor's driver, which the badge's BSP brings with it.
set -e
cd "$(dirname "$0")/.."
out=metadata/LICENSE
{
    echo "Descent for Tanmatsu"
    echo "===================="
    echo
    echo "The app is DXX-Rebirth with a port layer for the badge. Its licence is"
    echo "DXX-Rebirth's, which follows. The parts under other licences are listed"
    echo "in README.md of https://github.com/annejan/tanmatsu-descent and the"
    echo "full text of each licence is below."
    echo
    cat LICENSE
    for f in LICENSES/*.txt; do
        id=$(basename "$f" .txt)
        echo
        echo "=========================================================="
        echo "$id"
        echo "=========================================================="
        echo
        cat "$f"
    done
    echo
    echo "=========================================================="
    echo "The motion sensor's driver (nicolaielectronics/bmi270)"
    echo "=========================================================="
    echo
    cat tools/LICENSE-bmi270.txt
} > "$out"
wc -c "$out"
