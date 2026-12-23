#!/bin/sh
# Platforms attach a disk that belongs to root. This gives it to the user that the server runs as, and
# goes on as that user. It is also what `blood-license-server` is in the container, so that a
# command that is run by hand can't leave files behind that the server may not change.
set -eu
umask 077
data="${BLOOD_LICENSE_DATA:-/var/lib/blood-license}"
if [ "$(id -u)" = 0 ]; then
    mkdir -p "$data"
    chown -R license:license "$data"
    chmod 700 "$data"
    exec setpriv --reuid license --regid license --init-groups --no-new-privs /usr/local/lib/blood-license-server "$@"
fi
exec /usr/local/lib/blood-license-server "$@"
