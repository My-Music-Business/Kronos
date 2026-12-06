#!/bin/sh
# Proves a built Kronos is not a beta testers' build: no log, no report sheet, no report sender.
# Run it on every bundle or binary that is going into a regular release.
#
#   scripts/check-no-beta-diagnostics.sh path/to/Kronos.vst3 [path/to/Kronos.component ...]
#
# Exits 0 when every file under each path is free of the beta markers, 1 when any carries one, and 2
# when a path is missing. With --expect-beta it checks the opposite, for the beta package.
expect=none
if [ "$1" = "--expect-beta" ]; then expect=beta; shift; fi
if [ $# -eq 0 ]; then echo "usage: $0 [--expect-beta] <bundle or binary>..." >&2; exit 2; fi
status=0
for path in "$@"; do
    if [ ! -e "$path" ]; then echo "missing: $path" >&2; exit 2; fi
    found=$(find "$path" -type f -exec grep -l -a -e "KRONOS-BETA-DIAGNOSTICS-BUILD" -e "kronos-beta.log" -e "native/beta-feedback" -e "account/beta-feedback" -e "Report a bug or idea" -e "hello@jacklionaudio.com" {} + 2>/dev/null)
    if [ "$expect" = "beta" ]; then
        if [ -z "$found" ]; then echo "NOT A BETA BUILD: $path has no beta diagnostics"; status=1; else echo "beta diagnostics present: $path"; fi
    else
        if [ -n "$found" ]; then echo "BETA DIAGNOSTICS FOUND, not for a regular release: $found"; status=1; else echo "clean: $path"; fi
    fi
done
exit $status
