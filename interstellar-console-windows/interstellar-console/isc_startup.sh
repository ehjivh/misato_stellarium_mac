#!/bin/sh

DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR" || exit 1

# Launch ISC startup Tcl with all received args.
if [ -x "$DIR/exec_isc.tcl" ]; then
  "$DIR/exec_isc.tcl" "$@"
else
  exec tclsh "$DIR/exec_isc.tcl" "$@"
fi
