#!/usr/bin/env bash
# CI (release, Linux): Authenticode-sign the Windows build and make the installer.
#   sign-windows.sh <dir>
# <dir> holds qwertyengine-<version>-windows-x64.zip from the build. Needs
# osslsigncode, makensis, QWERTYENGINE_CODESIGN_P12 (base64 PKCS#12) and
# QWERTYENGINE_CODESIGN_PASSWORD. The certificate is self-signed, so SmartScreen
# still warns; the signature names the publisher and shows the files weren't
# changed after the release was built.
# Signs QwertyEngine.exe inside the zip, then builds
# qwertyengine-<version>-windows-x64-setup.exe from that zip (package-nsis.sh),
# with its uninstaller and the installer itself signed too.
set -euo pipefail
dir=$(realpath "${1:?asset dir}")
root=$(cd "$(dirname "$0")/../.." && pwd)
: "${QWERTYENGINE_CODESIGN_P12:?QWERTYENGINE_CODESIGN_P12 is not set}"
: "${QWERTYENGINE_CODESIGN_PASSWORD:?QWERTYENGINE_CODESIGN_PASSWORD is not set}"

zip=$(find "$dir" -maxdepth 1 -name 'qwertyengine-*-windows-x64.zip' | head -n 1)
[[ -n $zip ]] || { echo "no Windows zip in $dir" >&2; exit 1; }
name=$(basename "$zip" .zip)

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
umask 077
printf '%s' "$QWERTYENGINE_CODESIGN_P12" | base64 -d > "$work/identity.p12"
printf '%s' "$QWERTYENGINE_CODESIGN_PASSWORD" > "$work/pass"
# The PKCS#12 file uses the legacy (RC2/3DES) encryption that macOS's `security import`
# needs; OpenSSL 3 reads it only with -legacy. osslsigncode gets plain PEM files.
openssl pkcs12 -legacy -in "$work/identity.p12" -passin "file:$work/pass" -nokeys -clcerts \
  | openssl x509 -out "$work/cert.pem"
openssl pkcs12 -legacy -in "$work/identity.p12" -passin "file:$work/pass" -nocerts -nodes \
  | openssl pkey -out "$work/key.pem"

# Signs one PE file in place. makensis calls it too (SIGN_SCRIPT), for the
# uninstaller and the installer. A timestamp keeps the signature valid after
# the certificate expires; sign without one if the timestamp server is down.
signer=$work/sign-pe.sh
cat > "$signer" <<EOF
#!/usr/bin/env bash
set -euo pipefail
file=\$1
sign() {
  osslsigncode sign -certs "$work/cert.pem" -key "$work/key.pem" -h sha256 \\
    -n QwertyEngine -i https://github.com/jpsutton/QwertyEngine "\$@" -in "\$file" -out "\$file.signed"
}
if ! sign -ts http://timestamp.digicert.com; then
  echo "::warning::timestamp server failed; signing \$(basename "\$file") without a timestamp"
  rm -f "\$file.signed"
  sign
fi
mv "\$file.signed" "\$file"
osslsigncode verify -CAfile "$work/cert.pem" -in "\$file" >/dev/null
echo "signed \$(basename "\$file")"
EOF
chmod +x "$signer"

unzip -q "$zip" -d "$work"
"$signer" "$work/$name/QwertyEngine.exe"
rm -f "$zip"
(cd "$work" && zip -q -r -9 "$zip" "$name")

SIGN_SCRIPT=$signer "$root/scripts/ci/package-nsis.sh" "$zip" "$dir"
setup=$dir/$name-setup.exe
osslsigncode verify -CAfile "$work/cert.pem" -in "$setup"
ls -la "$dir"
