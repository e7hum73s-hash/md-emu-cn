#!/usr/bin/env bash
# Requires Linux, JDK 21, CMake >= 4.1, SDK 36 and NDK r30-beta1.
set -euo pipefail
package_dir="$(cd -- "$(dirname -- "$0")" && pwd)"
source_dir="$package_dir/build/upstream"
upstream_commit="1c12fac5ce49badaadff2e2f210dcc30b89f4943"
mkdir -p "$package_dir/build"
if [ ! -d "$source_dir/.git" ]; then
  mkdir -p "$source_dir"
  git -C "$source_dir" init
  git -C "$source_dir" remote add origin https://github.com/Rakashazi/emu-ex-plus-alpha.git
  git -C "$source_dir" fetch --depth=1 origin "$upstream_commit"
  git -C "$source_dir" checkout --detach FETCH_HEAD
fi
python3 "$package_dir/apply.py" "$source_dir"
python3 "$package_dir/assets/build-controller-overlay.py" "$source_dir/MD.emu/res/overlays/gpOverlay.png"
bash "$package_dir/tests/run.sh"
bash "$package_dir/tests/native-pad/run.sh" "$source_dir"
export IMAGINE_PATH="$source_dir/imagine"
export EMUFRAMEWORK_PATH="$source_dir/EmuFramework"
export IMAGINE_SDK_PATH="$package_dir/build/imagine-sdk"
: "$ANDROID_NDK_PATH"
: "$ANDROID_HOME"
mkdir -p "$IMAGINE_SDK_PATH"
if [ ! -f "$IMAGINE_SDK_PATH/.bundles-ready" ]; then
  (
    cd "$IMAGINE_PATH/bundle/all"
    bash makeAll-android-arm64.sh install
    bash makeAll-android-armv7.sh install
  )
  touch "$IMAGINE_SDK_PATH/.bundles-ready"
fi
if [ "${1:-}" = "--dependencies-only" ]; then exit 0; fi
# Upstream execute_process pipelines mkdir and the writer concurrently.
# Ensure these directories already exist before CMake configures either ABI.
for abi in arm64 armv7; do
  mkdir -p "$IMAGINE_PATH/build/android-$abi/gen" "$EMUFRAMEWORK_PATH/build/android-$abi/gen" "$source_dir/MD.emu/build/android-$abi/gen"
done
bash "$IMAGINE_PATH/android.sh" config --presets "arm64 armv7"
bash "$IMAGINE_PATH/android.sh" installLinks --presets "arm64 armv7" --config Release
bash "$EMUFRAMEWORK_PATH/android.sh" config --presets "arm64 armv7"
bash "$EMUFRAMEWORK_PATH/android.sh" installLinks --presets "arm64 armv7" --config Release
make -C "$source_dir/MD.emu" -f android.mk android-apk CONFIG=Release android_arch="arm64 armv7" V=1 -j"$(nproc)"
mkdir -p "$package_dir/dist"
cp "$source_dir/MD.emu/build/android/build/outputs/apk/release/MdEmu-release.apk" "$package_dir/dist/MDemu-CN-Search.apk"
# Include full corresponding modified source alongside any distributed binary.
tar --exclude=.git --exclude=build --exclude=.gradle -C "$source_dir" -czf "$package_dir/dist/MDemu-CN-corresponding-source.tar.gz" .
sha256sum "$package_dir/dist/MDemu-CN-Search.apk" > "$package_dir/dist/SHA256SUMS.txt"
