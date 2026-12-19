#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

PROJECT_PATH="${PROJECT_PATH:-${REPO_ROOT}/Builds/MacOSX/Kronos.xcodeproj}"
TARGET="${TARGET:-Kronos - All}"
CONFIGURATION="${CONFIGURATION:-Release}"
VERSION="${VERSION:-}"
PRODUCT_NAME="${PRODUCT_NAME:-Kronos}"
TEAM_ID="${TEAM_ID:-84KWJ3HCR4}"
OUTPUT_ROOT="${OUTPUT_ROOT:-${REPO_ROOT}/dist/macos}"
PKG_IDENTIFIER="${PKG_IDENTIFIER:-com.Jack_Lion.Kronos.installer}"
NOTARIZE="${NOTARIZE:-1}"
NOTARY_PROFILE="${NOTARY_PROFILE:-kronos-plugin}"
SKIP_XCODEBUILD="${SKIP_XCODEBUILD:-0}"
INCLUDE_SETUP_APP="${INCLUDE_SETUP_APP:-0}"
# Extra compiler definitions, for example the beta testers' build (docs/beta-feedback.md)
KRONOS_EXTRA_DEFINES="${KRONOS_EXTRA_DEFINES:-}"
KRONOS_OPENSSL_ROOT="${KRONOS_OPENSSL_ROOT:-${REPO_ROOT}/build/licensing-deps/openssl-universal}"
export KRONOS_OPENSSL_ROOT
VST3_INSTALL_LOCATION="${VST3_INSTALL_LOCATION:-Library/Audio/Plug-Ins/VST3}"
AU_INSTALL_LOCATION="${AU_INSTALL_LOCATION:-Library/Audio/Plug-Ins/Components}"
GUIDE_INSTALL_LOCATION="${GUIDE_INSTALL_LOCATION:-Library/Application Support/${PRODUCT_NAME}/User Guide}"

MACOS_APP_SIGNING_IDENTITY="${MACOS_APP_SIGNING_IDENTITY:-Developer ID Application: Jacob Leone (${TEAM_ID})}"
MACOS_INSTALLER_SIGNING_IDENTITY="${MACOS_INSTALLER_SIGNING_IDENTITY:-Developer ID Installer: Jacob Leone (${TEAM_ID})}"

if [[ -z "${VERSION}" ]]; then
  VERSION="$(sed -n 's/^[[:space:]]*#define[[:space:]]*JucePlugin_VersionString[[:space:]]*"\(.*\)"/\1/p' "${REPO_ROOT}/JuceLibraryCode/JucePluginDefines.h" | head -n1 || true)"
fi
VERSION="${VERSION//$'\r'/}"

if [[ ! "${VERSION}" =~ ^[0-9]+\.[0-9]+\.[0-9]+([.-][0-9A-Za-z.-]+)?$ ]]; then
  echo "ERROR: VERSION must be semver (for example 1.0.3 or 1.1.0-beta.1). Got '${VERSION:-<empty>}'." >&2
  exit 1
fi

if [[ -z "${MACOS_APP_SIGNING_IDENTITY}" ]]; then
  echo "ERROR: MACOS_APP_SIGNING_IDENTITY is required." >&2
  exit 1
fi

if [[ -z "${MACOS_INSTALLER_SIGNING_IDENTITY}" ]]; then
  echo "ERROR: MACOS_INSTALLER_SIGNING_IDENTITY is required." >&2
  exit 1
fi

BUILD_DIR="${REPO_ROOT}/Builds/MacOSX/build/${CONFIGURATION}"
STAGE_DIR="${OUTPUT_ROOT}/staging"
COMPONENT_PKG_DIR="${STAGE_DIR}/components"
DIST_XML="${STAGE_DIR}/distribution.xml"
VST3_COMPONENT_PKG="${COMPONENT_PKG_DIR}/${PRODUCT_NAME}-vst3.pkg"
AU_COMPONENT_PKG="${COMPONENT_PKG_DIR}/${PRODUCT_NAME}-au.pkg"
GUIDE_PAYLOAD_DIR="${STAGE_DIR}/guide-payload"
GUIDE_COMPONENT_PKG="${COMPONENT_PKG_DIR}/${PRODUCT_NAME}-guide.pkg"
SIGNED_PKG="${OUTPUT_ROOT}/${PRODUCT_NAME}-${VERSION}.pkg"
SHA_FILE="${SIGNED_PKG}.sha256"

VST3_SOURCE="${BUILD_DIR}/${PRODUCT_NAME}.vst3"
AU_SOURCE="${BUILD_DIR}/${PRODUCT_NAME}.component"

rm -rf "${OUTPUT_ROOT}"
mkdir -p "${OUTPUT_ROOT}" "${COMPONENT_PKG_DIR}" "${GUIDE_PAYLOAD_DIR}"

pushd "${REPO_ROOT}" >/dev/null

if [[ "${SKIP_XCODEBUILD}" != "1" ]]; then
  # The Xcode plugin targets copy what they build into ~/Library/Audio/Plug-Ins. A release build must not
  # replace the plugins installed on this Mac, so it builds from a copy of the project whose copy step
  # writes inside the build folder. The copy sits beside the original, so every relative path still holds.
  RELEASE_PROJECT="$(dirname "${PROJECT_PATH}")/${PRODUCT_NAME}-release.xcodeproj"
  rm -rf "${RELEASE_PROJECT}"
  ditto "${PROJECT_PATH}" "${RELEASE_PROJECT}"
  trap 'rm -rf "${RELEASE_PROJECT}"' EXIT
  perl -0pi -e 's#\$\{HOME\}/Library/Audio/Plug-Ins/#\$\{PROJECT_DIR\}/build/plugin-copy/#g; s#\$\(HOME\)/Library/Audio/Plug-Ins/#\$(PROJECT_DIR)/build/plugin-copy/#g' \
    "${RELEASE_PROJECT}/project.pbxproj"
  if grep -q "Library/Audio/Plug-Ins" "${RELEASE_PROJECT}/project.pbxproj"; then
    echo "ERROR: The release project still copies into Library/Audio/Plug-Ins." >&2
    exit 1
  fi

  xcodebuild \
    -project "${RELEASE_PROJECT}" \
    -target "${TARGET}" \
    -configuration "${CONFIGURATION}" \
    -jobs "${KRONOS_BUILD_JOBS:-6}" \
    ONLY_ACTIVE_ARCH=NO \
    CODE_SIGN_STYLE=Manual \
    OTHER_CPLUSPLUSFLAGS="\$(inherited) -I\"${KRONOS_OPENSSL_ROOT}/include\"" \
    OTHER_LDFLAGS="\$(inherited) \"${KRONOS_OPENSSL_ROOT}/lib/libcrypto.a\"" \
    CODE_SIGN_IDENTITY=- \
    DEVELOPMENT_TEAM= \
    GCC_PREPROCESSOR_DEFINITIONS="\$(inherited) JUCE_UNIT_TESTS=1 KRONOS_BETA_VERSION=\"${VERSION}\" ${KRONOS_EXTRA_DEFINES}" \
    clean build
fi

if [[ ! -d "${VST3_SOURCE}" ]]; then
  echo "ERROR: Expected VST3 artifact not found: ${VST3_SOURCE}" >&2
  exit 1
fi

if [[ ! -d "${AU_SOURCE}" ]]; then
  echo "ERROR: Expected AU artifact not found: ${AU_SOURCE}" >&2
  exit 1
fi

# Enforce test gate for release packaging. Any failing test aborts the release build.
if [[ "${CONFIGURATION}" == "Release" ]]; then
  echo "[macos-release] Running embedded test suite gate (Release)..."
  TEST_APP_BINARY="${BUILD_DIR}/${PRODUCT_NAME}.app/Contents/MacOS/${PRODUCT_NAME}"
  if [[ "${SKIP_XCODEBUILD}" == "1" && -z "${KRONOS_PREBUILT_TEST_APP:-}" ]]; then
    # Xcode post-build mode without an explicitly selected test binary may not have JUCE_UNIT_TESTS enabled.
    "${REPO_ROOT}/scripts/run_tests_macos.sh" "Release"
  else
    # When packaging an already built candidate, test the exact Standalone sibling of its AU and VST3.
    if [[ "${SKIP_XCODEBUILD}" == "1" && "${KRONOS_PREBUILT_TEST_APP}" != "${TEST_APP_BINARY}" ]]; then
      echo "ERROR: Prebuilt test app must be the Standalone sibling of the candidate bundles." >&2
      exit 1
    fi
    "${REPO_ROOT}/scripts/run_tests_macos.sh" "Release" --skip-build --app-binary "${TEST_APP_BINARY}"
  fi
fi

# The build signs ad hoc; the Developer ID signature, hardened runtime and timestamp are applied here.
sign_bundle() {
  local path="$1"
  codesign --force --deep --options runtime --timestamp --sign "${MACOS_APP_SIGNING_IDENTITY}" "${path}"
  codesign --verify --deep --strict --verbose=2 "${path}"
}

for bundle in "${VST3_SOURCE}" "${AU_SOURCE}"; do
  mkdir -p "$bundle/Contents/Resources"
  cp "${KRONOS_OPENSSL_ROOT}/share/openssl/LICENSE.txt" "$bundle/Contents/Resources/OpenSSL-LICENSE.txt"
  sign_bundle "$bundle"
done

# The reviewed PDF is the guide; the old Markdown manual is not shipped beside it.
guide_pdf="${REPO_ROOT}/output/pdf/Kronos User Guide.pdf"
guide_checksum="${REPO_ROOT}/output/pdf/Kronos User Guide.sha256"
if [[ ! -f "${guide_pdf}" || ! -f "${guide_checksum}" ]]; then
  echo "ERROR: The approved guide PDF and checksum are required." >&2
  exit 1
fi
guide_expected="$(cat "${guide_checksum}")"
guide_actual="$(shasum -a 256 "${guide_pdf}" | awk '{print $1}')"
if [[ ! "${guide_expected}" =~ ^[0-9a-f]{64}$ || "${guide_actual}" != "${guide_expected}" ]]; then
  echo "ERROR: The approved guide PDF checksum did not match." >&2
  exit 1
fi
cp "${guide_pdf}" "${GUIDE_PAYLOAD_DIR}/Kronos User Guide.pdf"


# The OFL requires the licence to travel with the embedded fonts.
mkdir -p "${GUIDE_PAYLOAD_DIR}/Font Licenses"
cp "${REPO_ROOT}"/Resources/fonts/*-OFL.txt "${GUIDE_PAYLOAD_DIR}/Font Licenses/"

pkgbuild \
  --component "${VST3_SOURCE}" \
  --identifier "${PKG_IDENTIFIER}.vst3" \
  --version "${VERSION}" \
  --install-location "${VST3_INSTALL_LOCATION}" \
  "${VST3_COMPONENT_PKG}"

pkgbuild \
  --component "${AU_SOURCE}" \
  --identifier "${PKG_IDENTIFIER}.au" \
  --version "${VERSION}" \
  --install-location "${AU_INSTALL_LOCATION}" \
  "${AU_COMPONENT_PKG}"

pkgbuild \
  --root "${GUIDE_PAYLOAD_DIR}" \
  --identifier "${PKG_IDENTIFIER}.guide" \
  --version "${VERSION}" \
  --install-location "${GUIDE_INSTALL_LOCATION}" \
  "${GUIDE_COMPONENT_PKG}"

setup_line=""
setup_choice=""
setup_conclusion=""
product_resources=()
if [[ "${INCLUDE_SETUP_APP}" == "1" ]]; then
  setup_source="${BUILD_DIR}/${PRODUCT_NAME}.app"
  setup_component="${COMPONENT_PKG_DIR}/${PRODUCT_NAME}-app.pkg"
  setup_resources="${STAGE_DIR}/installer-resources"

  if [[ ! -d "${setup_source}" ]]; then
    echo "ERROR: Standalone app is required for activation setup." >&2
    exit 1
  fi

  mkdir -p "${setup_source}/Contents/Resources"
  cp "${KRONOS_OPENSSL_ROOT}/share/openssl/LICENSE.txt" "${setup_source}/Contents/Resources/OpenSSL-LICENSE.txt"
  sign_bundle "${setup_source}"
  pkgbuild --component "${setup_source}" \
    --identifier "${PKG_IDENTIFIER}.app" \
    --version "${VERSION}" \
    --install-location "Applications" "${setup_component}"

  mkdir -p "${setup_resources}"
  cat > "${setup_resources}/Activation.html" <<'HTML'
<!doctype html>
<html lang="en">
<head><meta charset="utf-8"><title>Finish Kronos setup</title></head>
<body>
<h1>Finish Kronos setup</h1>
<p>Open Kronos from Applications and enter the licence key from your Library at plugins.jacklionaudio.com.</p>
<p>Kronos counts no time until it is activated. One activation covers every project on this Mac.</p>
</body>
</html>
HTML

  setup_line='<line choice="choice.app"/>'
  setup_conclusion='<conclusion file="Activation.html"/>'
  setup_choice="$(cat <<EOF
  <choice id="choice.app" visible="true" selected="true" enabled="true" title="Kronos app" description="Install the standalone app, which can also activate Kronos">
    <pkg-ref id="${PKG_IDENTIFIER}.app"/>
  </choice>
  <pkg-ref id="${PKG_IDENTIFIER}.app" version="${VERSION}">$(basename "${setup_component}")</pkg-ref>
EOF
)"
  product_resources=(--resources "${setup_resources}")
fi

cat > "${DIST_XML}" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>${PRODUCT_NAME} ${VERSION}</title>
  <options customize="always" require-scripts="false"/>
  ${setup_conclusion}
  <domains enable_anywhere="false" enable_currentUserHome="true" enable_localSystem="true"/>
  <choices-outline>
    <line choice="choice.vst3"/>
    <line choice="choice.au"/>
    <line choice="choice.guide"/>
    ${setup_line}
  </choices-outline>
  <choice id="choice.vst3" visible="true" selected="true" enabled="true" title="${PRODUCT_NAME} VST3" description="Install VST3 plugin format">
    <pkg-ref id="${PKG_IDENTIFIER}.vst3"/>
  </choice>
  <choice id="choice.au" visible="true" selected="true" enabled="true" title="${PRODUCT_NAME} AU" description="Install Audio Unit plugin format">
    <pkg-ref id="${PKG_IDENTIFIER}.au"/>
  </choice>
  <choice id="choice.guide" visible="true" selected="true" enabled="true" title="${PRODUCT_NAME} User Guide" description="Install the Kronos User Guide (PDF)">
    <pkg-ref id="${PKG_IDENTIFIER}.guide"/>
  </choice>
  ${setup_choice}
  <pkg-ref id="${PKG_IDENTIFIER}.vst3" version="${VERSION}">$(basename "${VST3_COMPONENT_PKG}")</pkg-ref>
  <pkg-ref id="${PKG_IDENTIFIER}.au" version="${VERSION}">$(basename "${AU_COMPONENT_PKG}")</pkg-ref>
  <pkg-ref id="${PKG_IDENTIFIER}.guide" version="${VERSION}">$(basename "${GUIDE_COMPONENT_PKG}")</pkg-ref>
</installer-gui-script>
EOF

productbuild \
  --distribution "${DIST_XML}" \
  ${product_resources[@]+"${product_resources[@]}"} \
  --package-path "${COMPONENT_PKG_DIR}" \
  --identifier "${PKG_IDENTIFIER}" \
  --version "${VERSION}" \
  --sign "${MACOS_INSTALLER_SIGNING_IDENTITY}" \
  "${SIGNED_PKG}"

if [[ "${NOTARIZE}" == "1" ]]; then
  submit_output="$(xcrun notarytool submit "${SIGNED_PKG}" --keychain-profile "${NOTARY_PROFILE}" 2>&1 || true)"
  echo "${submit_output}"

  submission_id="$(printf '%s\n' "${submit_output}" | sed -n 's/^ *id: *//p' | head -n1)"
  if [[ -z "${submission_id}" ]]; then
    echo "ERROR: Failed to parse notary submission ID." >&2
    exit 1
  fi

  wait_ok=0
  for attempt in 1 2 3; do
    if xcrun notarytool wait "${submission_id}" --keychain-profile "${NOTARY_PROFILE}" --timeout 20m; then
      wait_ok=1
      break
    fi
    echo "Warning: notarytool wait failed on attempt ${attempt}/3, retrying..." >&2
    sleep 5
  done

  if [[ "${wait_ok}" != "1" ]]; then
    echo "ERROR: Notarization wait failed for submission ${submission_id}." >&2
    xcrun notarytool log "${submission_id}" --keychain-profile "${NOTARY_PROFILE}" || true
    exit 1
  fi

  xcrun stapler staple "${SIGNED_PKG}"
  spctl -a -vv --type install "${SIGNED_PKG}"
else
  if ! spctl -a -vv --type install "${SIGNED_PKG}"; then
    echo "Warning: installer is signed but not notarized (expected with NOTARIZE=0)." >&2
  fi
fi
shasum -a 256 "${SIGNED_PKG}" > "${SHA_FILE}"

popd >/dev/null

echo "Release package ready: ${SIGNED_PKG}"
echo "SHA256 file ready: ${SHA_FILE}"
