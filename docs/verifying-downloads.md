# Checking a download

Every release file comes with a GPG signature, and the release includes a
signed `SHA256SUMS`. The release key is
[`packaging/qwertyengine-signing-key.asc`](../packaging/qwertyengine-signing-key.asc),
fingerprint `FE84 8CF1 4D3D 8D82 E628  C61D 5E58 7094 C4D1 F1A6`.

```bash
gpg --import qwertyengine-signing-key.asc
```

```bash
gpg --verify SHA256SUMS.sig SHA256SUMS && sha256sum --check --ignore-missing SHA256SUMS
```

`QwertyEngine.app`, `QwertyEngine.exe` and the Windows installer are also
code-signed with
[`packaging/qwertyengine-codesign.crt`](../packaging/qwertyengine-codesign.crt), a
self-signed certificate for "QwertyEngine (jpsutton)" with SHA-256 fingerprint
`58:98:CA:AB:7E:99:F3:A7:50:F5:F8:41:B9:C8:00:17:31:44:A0:5E:D2:F7:92:3F:A3:FA:8B:DB:E7:04:DC:0A`.
The certificate is not from a public authority, so Windows SmartScreen and
macOS Gatekeeper still warn on first start.
