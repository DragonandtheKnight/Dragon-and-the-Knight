#!/usr/bin/env bash
# Signs a macOS executable with a Developer ID certificate and notarizes it so
# Gatekeeper accepts it. A bare executable cannot be stapled, so Gatekeeper
# looks the notarization ticket up online the first time the game runs.
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "usage: $0 <executable>" >&2
  exit 2
fi
binary=$1

required=(
  MACOS_CERTIFICATE_P12
  MACOS_CERTIFICATE_PASSWORD
  APPLE_API_KEY_P8
  APPLE_API_KEY_ID
  APPLE_API_ISSUER_ID
)
missing=()
for name in "${required[@]}"; do
  if [[ -z "${!name:-}" ]]; then
    missing+=("$name")
  fi
done
if [[ ${#missing[@]} -gt 0 ]]; then
  # A published release must never ship an unsigned macOS build; manual
  # snapshot runs may, so the workflow stays usable without the secrets.
  if [[ "${GITHUB_REF_TYPE:-}" == tag ]]; then
    echo "::error::Missing signing secrets: ${missing[*]}" >&2
    exit 1
  fi
  echo "::warning::Skipping macOS signing; missing secrets: ${missing[*]}"
  exit 0
fi

work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/sign-macos.XXXXXX")
keychain="$work/signing.keychain-db"
keychain_password=$(openssl rand -base64 24)
original_keychains=()
while IFS= read -r line; do
  line=${line#"${line%%[![:space:]]*}"}
  line=${line#\"}
  original_keychains+=("${line%\"}")
done < <(security list-keychains -d user)
cleanup() {
  security list-keychains -d user -s \
    ${original_keychains[@]+"${original_keychains[@]}"} 2>/dev/null || true
  security delete-keychain "$keychain" 2>/dev/null || true
  rm -rf "$work"
}
trap cleanup EXIT

echo '==> Creating a temporary keychain'
printf '%s' "$MACOS_CERTIFICATE_P12" | base64 --decode > "$work/certificate.p12"
security create-keychain -p "$keychain_password" "$keychain"
security set-keychain-settings -lut 3600 "$keychain"
security unlock-keychain -p "$keychain_password" "$keychain"
# codesign only finds private keys and chain certificates in keychains on the
# search list.
security list-keychains -d user -s "$keychain" \
  ${original_keychains[@]+"${original_keychains[@]}"}

echo '==> Importing the Developer ID G2 intermediate certificate'
curl -fsSL --retry 3 -o "$work/DeveloperIDG2CA.cer" \
  https://www.apple.com/certificateauthority/DeveloperIDG2CA.cer
security import "$work/DeveloperIDG2CA.cer" -k "$keychain"

echo '==> Importing the signing certificate'
security import "$work/certificate.p12" -k "$keychain" \
  -P "$MACOS_CERTIFICATE_PASSWORD" -T /usr/bin/codesign
echo '==> Allowing codesign to use the private key'
security set-key-partition-list -S apple-tool:,apple: -s \
  -k "$keychain_password" "$keychain" > /dev/null

echo '==> Finding the Developer ID Application identity'
security find-identity -v -p codesigning "$keychain"
identity=$(security find-identity -v -p codesigning "$keychain" |
  awk '/"Developer ID Application:/ { print $2; exit }')
if [[ -z "$identity" ]]; then
  echo '::error::The certificate has no Developer ID Application identity.' >&2
  exit 1
fi

echo '==> Signing the executable'
codesign --force --sign "$identity" --keychain "$keychain" \
  --options runtime --timestamp "$binary"
codesign --verify --strict --verbose=2 "$binary"

echo '==> Notarizing the executable'
printf '%s' "$APPLE_API_KEY_P8" > "$work/api-key.p8"
ditto -c -k --keepParent "$binary" "$work/notarize.zip"
xcrun notarytool submit "$work/notarize.zip" \
  --key "$work/api-key.p8" \
  --key-id "$APPLE_API_KEY_ID" \
  --issuer "$APPLE_API_ISSUER_ID" \
  --wait --timeout 30m --output-format json > "$work/result.json"

status=$(plutil -extract status raw "$work/result.json")
if [[ "$status" != Accepted ]]; then
  submission=$(plutil -extract id raw "$work/result.json")
  echo "::error::Notarization finished with status: $status" >&2
  xcrun notarytool log "$submission" \
    --key "$work/api-key.p8" \
    --key-id "$APPLE_API_KEY_ID" \
    --issuer "$APPLE_API_ISSUER_ID" >&2 || true
  exit 1
fi
echo "Signed and notarized $binary"
