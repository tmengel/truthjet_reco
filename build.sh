#!/bin/bash
# Build and install libtruthjetfixer into ./install (or the directory given as the first argument).
# Run in the same sPHENIX environment as the macro that will use it, e.g.
#   source /opt/sphenix/core/bin/sphenix_setup.sh -n new
#   ./build.sh
# then, before running a macro:
#   source $OPT_SPHENIX/bin/setup_local.sh $PWD/install
set -e
TOP=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
INSTALL=${1:-$TOP/install}
[ -n "$OFFLINE_MAIN" ] || { echo "set up the sPHENIX environment first"; exit 1; }
mkdir -p "$TOP/build" "$INSTALL"
cd "$TOP/build"
[ -e Makefile ] || "$TOP/src/autogen.sh" --prefix="$INSTALL"
make -j4 install
echo "installed in $INSTALL; use with: source \$OPT_SPHENIX/bin/setup_local.sh $INSTALL"
