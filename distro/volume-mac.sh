#!/bin/sh
# Stands in for package/volume when Albatross is tried on the Mac (run.sh): the
# buttons for the volume then change the Mac's own.
case $1 in
    set)
        muted=false
        if [ "$3" = off ]; then muted=true; fi
        osascript -e "set volume output volume $2 output muted $muted"
        ;;
    show) ;;
    # The keys are taken care of by macOS.
    *) exit 1 ;;
esac
level=$(osascript -e 'output volume of (get volume settings)')
muted=$(osascript -e 'output muted of (get volume settings)')
# A screen with sound of its own has no volume that the Mac can change.
case $level in '' | *[!0-9]*) level=-1 ;; esac
if [ "$muted" = true ]; then muted=1; else muted=0; fi
echo "$level $muted"
