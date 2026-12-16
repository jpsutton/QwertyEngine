#!/usr/bin/env bash
# CI (release): GPG-sign every release asset.
#   sign-release.sh <dir>
# Needs QWERTYENGINE_GPG_KEY (armored private key, no passphrase). Writes:
#   <file>.sig         a detached signature for every file
#   SHA256SUMS(.sig)   checksums of every file, signed
#   qwertyengine-signing-key.asc  the public key
set -euo pipefail
dir=$(realpath "${1:?asset dir}")
: "${QWERTYENGINE_GPG_KEY:?QWERTYENGINE_GPG_KEY is not set}"
cd "$dir"
rm -f ./*.sig SHA256SUMS* qwertyengine-signing-key.asc

export GNUPGHOME
GNUPGHOME=$(mktemp -d)
trap 'gpgconf --kill all; rm -rf "$GNUPGHOME"' EXIT
gpg --batch --quiet --import <<<"$QWERTYENGINE_GPG_KEY"
fpr=$(gpg --batch --with-colons --list-secret-keys | awk -F: '/^fpr/ {print $10; exit}')
echo "signing with $fpr"

for file in ./*; do
  [[ -f $file ]] || continue
  gpg --batch --yes --local-user "$fpr" --detach-sign --no-armor "$file"
done
gpg --batch --armor --export "$fpr" > qwertyengine-signing-key.asc
sha256sum -- * | grep -v ' SHA256SUMS' > SHA256SUMS
gpg --batch --yes --local-user "$fpr" --detach-sign --no-armor SHA256SUMS

for sig in ./*.sig; do
  gpg --batch --quiet --verify "$sig" "${sig%.sig}"
done
ls -la
