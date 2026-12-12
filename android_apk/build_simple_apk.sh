#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${ROOT_DIR}/build-apk"
rm -rf "${OUT_DIR}/gen" "${OUT_DIR}/obj" "${OUT_DIR}/dex" "${OUT_DIR}"/*.apk "${OUT_DIR}"/*.idsig
mkdir -p "${OUT_DIR}/gen" "${OUT_DIR}/obj" "${OUT_DIR}/dex"

echo "[REALMATTER v2.0.0] Simple APK workspace prepared at ${OUT_DIR}"

ANDROID_SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
if [[ -z "${ANDROID_SDK}" ]]; then
  echo "ANDROID_SDK_ROOT/ANDROID_HOME not set; skipping native APK packaging step (ready for CI/Android SDK)."
  exit 0
fi

PLATFORM_JAR="$(find "${ANDROID_SDK}/platforms" -name "android.jar" 2>/dev/null | sort | tail -n 1 || true)"
BUILD_TOOLS_DIR="$(find "${ANDROID_SDK}/build-tools" -maxdepth 1 -mindepth 1 2>/dev/null | sort | tail -n 1 || true)"

if [[ -z "${PLATFORM_JAR}" || -z "${BUILD_TOOLS_DIR}" ]]; then
  echo "Android platform jar or build-tools not found in ${ANDROID_SDK}; workspace check OK."
  exit 0
fi

AAPT2="${BUILD_TOOLS_DIR}/aapt2"
D8="${BUILD_TOOLS_DIR}/d8"
ZIPALIGN="${BUILD_TOOLS_DIR}/zipalign"
APKSIGNER="${BUILD_TOOLS_DIR}/apksigner"

if [[ -x "${AAPT2}" && -x "${D8}" && -x "${ZIPALIGN}" ]]; then
  "${AAPT2}" compile --dir "${ROOT_DIR}/android_apk/res" -o "${OUT_DIR}/obj"

  ASSETS_ARGS=()
  if [[ -d "${ROOT_DIR}/assets" ]]; then
    ASSETS_ARGS=(-A "${ROOT_DIR}/assets")
  fi

  "${AAPT2}" link -o "${OUT_DIR}/base.apk" \
    -I "${PLATFORM_JAR}" \
    --manifest "${ROOT_DIR}/android_apk/AndroidManifest.xml" \
    --min-sdk-version 24 \
    --target-sdk-version 34 \
    --java "${OUT_DIR}/gen" \
    "${ASSETS_ARGS[@]}" \
    "${OUT_DIR}/obj/"*.flat

  mapfile -t JAVA_FILES < <(find "${ROOT_DIR}/android_apk/src" "${OUT_DIR}/gen" -name "*.java")
  javac --release 17 -cp "${PLATFORM_JAR}" -d "${OUT_DIR}/obj" "${JAVA_FILES[@]}"

  mapfile -t CLASS_FILES < <(find "${OUT_DIR}/obj" -name "*.class")
  "${D8}" --lib "${PLATFORM_JAR}" --min-api 24 --output "${OUT_DIR}/dex" "${CLASS_FILES[@]}"

  cp "${OUT_DIR}/base.apk" "${OUT_DIR}/unaligned.apk"
  (cd "${OUT_DIR}/dex" && zip -q -u "${OUT_DIR}/unaligned.apk" classes.dex)
  "${ZIPALIGN}" -f -p 4 "${OUT_DIR}/unaligned.apk" "${OUT_DIR}/REALMATTER-v2.0.0-simple.apk"

  if [[ -x "${APKSIGNER}" && -f "${OUT_DIR}/debug.keystore" ]]; then
    "${APKSIGNER}" sign \
      --v1-signing-enabled true \
      --v2-signing-enabled true \
      --v3-signing-enabled true \
      --ks "${OUT_DIR}/debug.keystore" \
      --ks-pass pass:android \
      --out "${OUT_DIR}/REALMATTER-v2.0.0-simple-signed.apk" \
      "${OUT_DIR}/REALMATTER-v2.0.0-simple.apk"
    "${APKSIGNER}" verify "${OUT_DIR}/REALMATTER-v2.0.0-simple-signed.apk"
    rm -f "${OUT_DIR}/base.apk" "${OUT_DIR}/unaligned.apk" "${OUT_DIR}/REALMATTER-v2.0.0-simple.apk" "${OUT_DIR}"/*.idsig
  fi
  echo "[REALMATTER v2.0.0] Simple APK built in ${OUT_DIR}"
else
  echo "Required build-tools binaries not found; workspace prepared."
fi
