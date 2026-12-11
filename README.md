<<<<<<< HEAD
# REALMATTER (RM) — v2.0.0 GitHub Release + Simple APK Test Build

Modular C++17 particle simulation engine designed for **Android + Termux** (CMake + Clang/GCC, zero external dependencies).

## Milestone v2.0.0 Scope
- **GitHub Ready Package**:
  - `.gitignore`, GitHub Actions CI workflow (`.github/workflows/build-and-test.yml`), and `GitHubReleaseHelper` metadata/export helpers (`generateGitHubReleaseNotes`, `buildSimpleApkManifestSummary`)
- **Simple APK Test Build**:
  - `android_apk/AndroidManifest.xml`, `android_apk/res/values/strings.xml`, `android_apk/src/com/realmatter/v2/MainActivity.java`, and `android_apk/build_simple_apk.sh`
- **Inherited v1.7.0 & v1.5.0 Features**:
  - `Wall`, `Electric`, `Air & Air Pressure`, `150 Elements + Texture`, `Canfallnable Element Tool & Pressure Push`, `Solid`/`Liquid`/`Gas`/`Radioactive` phases, `Save`/`Undo`/`Redo`, `Gravity`, `Stream Pressure`, and `GuiSystem` toolbar controls

## Roadmap Note for v5.0.0
- At **v5.0.0**, REALMATTER will include a full playable game mode with interactive **GUI**.

## Push to GitHub & Build/Test in Termux
```bash
clear
unzip -o /sdcard/Download/REALMATTER_v2_0_0_release.zip -d ~/REALMATTER_v2_0_0
cd ~/REALMATTER_v2_0_0
cmake -S . -B build -DRM_BUILD_TESTS=ON
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
bash android_apk/build_simple_apk.sh
```

## Memory Accounting Note
`MemoryBudget` tracks **estimated particle payload memory** (`sizeof(ParticleSlot)` per slot).
It does **not** include OS page overhead, allocator headers, container control structures, `SpatialGrid` storage, `MaterialTable` entries, snapshot/undo/redo buffers, or GUI framebuffer memory.
=======
Hello 
>>>>>>> origin/main
