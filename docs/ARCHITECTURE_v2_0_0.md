# REALMATTER v2.0.0 Architecture

## 1. GitHub Integration & Release Metadata
- Includes `.gitignore` and `.github/workflows/build-and-test.yml` for automated CTest verification and simple APK artifact generation on push/PR/manual dispatch.
- Adds `rm::core::buildReleaseTag()` and `rm::core::buildSimpleApkBuildSummary()` for deterministic version/APK metadata checks.

## 2. Simple APK Test Build
- Provides a lightweight standalone Android test activity (`MainActivity.java`), manifest (`AndroidManifest.xml`), resource strings, and `build_simple_apk.sh` script.

## 3. v5.0.0 Playable Game + GUI Target
- Reserved milestone target: a playable game experience with an integrated interactive GUI in `v5.0.0`.
