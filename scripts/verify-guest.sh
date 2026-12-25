#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
if [ "$(uname -s)" != SunOS ] || ! grep -i openindiana /etc/release >/dev/null; then
    echo "Run inside OpenIndiana. No native verification performed." >&2
    exit 1
fi
umask 077
log=$(mktemp ./guest-verification.XXXXXX) || exit 1
echo "Writing checks to $log"
code=0
(
    date -u
    sh scripts/build-openindiana.sh || exit 1
    echo "Installed application smoke check"
    QT_QPA_PLATFORM="${OICC_TEST_PLATFORM:-offscreen}" "$HOME/.local/bin/oicc" --smoke || exit 1
    echo "Automated checks finished. Check for skipped tests and complete the manual checklist."
) >"$log" 2>&1 || code=$?
cat "$log"
echo "Review $log for identifying information before sharing it."
exit "$code"
