#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p local/keys
[ ! -e local/keys/update-private.pem ] || { printf 'A local key already exists; not replacing it.\n' >&2;exit 1; }
umask 077
openssl genpkey -algorithm ED25519 -out local/keys/update-private.pem
openssl pkey -in local/keys/update-private.pem -pubout -outform DER -out local/keys/update-public.der
python3 - <<'PY'
from pathlib import Path
root=Path('local/keys');data=(root/'update-public.der').read_bytes()
assert len(data)==44 and data[:12]==bytes.fromhex('302a300506032b6570032100')
(root/'update-public.key').write_bytes(data[12:])
PY
printf 'Local development keys created. Never commit the private key.\n'
