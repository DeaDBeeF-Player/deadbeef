#!/bin/bash
set -e

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

. build_data/VERSION
VERSION=$DDB_VERSION
echo "${GITHUB_BUILD_NUMBER}" > build_data/BUILD_NUMBER

. ci_scripts/release_tag.sh
if [ -n "$RC_NUMBER" ]; then
    # The revision of the packages: package managers take 1.11.0-2 (RC2) as an update of 1.11.0-1 (RC1)
    echo "$RC_NUMBER" > build_data/VERSION_SUFFIX
fi
# Shown next to the version on Linux and Windows. The Mac build gets it from scripts/setup_xcode_variables.sh
GIT_REVISION=${GITHUB_SHA:0:9}

case "$BUILD_OS_NAME" in
    linux)
        ls -l .
        HOST_ARCH="$(uname -m)"
        if [ -z "$BUILD_ARCH" ]; then
            case "$HOST_ARCH" in
                x86_64)
                    BUILD_ARCH="x86_64"
                    ;;
                aarch64|arm64)
                    BUILD_ARCH="aarch64"
                    ;;
                *)
                    echo "Unsupported architecture: $HOST_ARCH"
                    exit 1
                    ;;
            esac
        fi
#        echo "building for i686"
#        ARCH=i686 ./scripts/static_build_meson.sh
#        ARCH=i686 ./scripts/portable_package_static.sh
        if [[ "$HOST_ARCH" != "$BUILD_ARCH" && "$BUILD_ARCH" == "x86_64" ]]; then
            export STRIP="x86_64-linux-gnu-strip"
        fi
        echo "Building for $BUILD_ARCH"
        ARCH=$BUILD_ARCH ./scripts/static_build_meson.sh -Dgit_revision=$GIT_REVISION $@
        ARCH=$BUILD_ARCH ./scripts/portable_package_static.sh $@
        if ! $DEBUG; then
            echo "Making deb package"
            ARCH=$BUILD_ARCH ./tools/packages/debian.sh
            echo "Making arch package"
            ARCH=$BUILD_ARCH ./tools/packages/arch.sh
            echo "Making source tarball"
            # The content of HEAD and of the checked out submodules, but for what meson/dist.py removes.
            # --no-tests: the check of meson dist would build everything a second time, the workflows run the tests
            # by themselves.
            # --allow-dirty: files in build_data were overwritten above.
            DIST_BUILD=${BUILD_DIR:-build/static-$BUILD_ARCH}
            (
                if [ -n "$CI" ]; then
                    # The checkout of a CI container can be owned by another user, which git refuses to read
                    export XDG_CONFIG_HOME="$(mktemp -d)"
                    trap 'rm -rf "$XDG_CONFIG_HOME"' EXIT
                    mkdir "$XDG_CONFIG_HOME/git"
                    printf '[safe]\n\tdirectory = *\n' > "$XDG_CONFIG_HOME/git/config"
                fi
                meson dist -C "$DIST_BUILD" --formats bztar --no-tests --allow-dirty
            )
            cp "$DIST_BUILD/meson-dist/deadbeef-$VERSION.tar.bz2" .
        fi
    ;;
    osx)
        echo "Install xcbeautify and gettext ..."
        # gettext: msgfmt makes the translations, see scripts/xcode_localization.sh
        brew install xcbeautify gettext 1> /dev/null 2> /dev/null
        echo "Write build number ..."
        SRCROOT='./osx' ./scripts/setup_xcode_variables.sh
        echo "Check the compiler flags ..."
        python3 scripts/check_release_flags.py osx/deadbeef.xcodeproj external/jansson/jansson.xcodeproj \
            plugins/sid/sid.xcodeproj external/libsidplayfp/Xcode/sidplayfp/sidplayfp.xcodeproj \
            osx/deps/libzip-1.12.1/xcode/libzip.xcodeproj external/mp4p/projects/Xcode/mp4p.xcodeproj \
            external/ddb_dsp_libretro/Xcode/ddb_dsp_libretro/ddb_dsp_libretro.xcodeproj
        echo "Build & run tests ..."
        mkdir -p osx/build/reports
        mkdir -p osx/build/Release
        xcodebuild "MACOSX_DEPLOYMENT_TARGET=12.0" "REQUIRE_LOCALIZATION=YES" test -project osx/deadbeef.xcodeproj -scheme deadbeef -configuration Release | tee osx/build/Release/test.log | xcbeautify --report junit --report-path "osx/build/reports"  ; test ${PIPESTATUS[0]} -eq 0
        echo "Build DeaDBeeF.app ..."
        xcodebuild "MACOSX_DEPLOYMENT_TARGET=12.0" "REQUIRE_LOCALIZATION=YES" -project osx/deadbeef.xcodeproj -target DeaDBeeF -configuration Release | tee osx/build/Release/build.log | xcbeautify ; test ${PIPESTATUS[0]} -eq 0
        for lang in $(grep -v '^#' po/LINGUAS); do
            if [ ! -s "osx/build/Release/DeaDBeeF.app/Contents/Resources/locale/$lang/LC_MESSAGES/deadbeef.mo" ]; then
                echo "The translation $lang is missing in DeaDBeeF.app"
                exit 1
            fi
        done
        echo "Check the libraries of the plugins ..."
        python3 scripts/check_library_paths.py osx/build/Release/DeaDBeeF.app
        cd osx/build/Release
        # -y keeps the symbolic links of the frameworks: with copies in their place the signature of the app is invalid
        zip -ry deadbeef-${VERSION}-macos-universal.zip DeaDBeeF.app
        zip -ry deadbeef-${VERSION}-macos-dSYM.zip *.dSYM
        echo "Check the signature of the packed app ..."
        rm -rf package-check
        unzip -q deadbeef-${VERSION}-macos-universal.zip -d package-check
        codesign --verify --deep --strict package-check/DeaDBeeF.app
        rm -rf package-check
        cd ../../..
    ;;
    windows)
        # The Windows build is cross-compiled on Linux, using llvm-mingw (clang), MSYS2 packages for the
        # dependencies. The installers are built separately, see ci_scripts/windows_innosetup.sh.
        # LLVM_MINGW_VERSION and WINDOWS_MSYS2_PACKAGES, shared with scripts/setup_windows_cross.sh
        source ci_scripts/windows_cross_packages.sh

        export WINDOWS_CROSS_DIR="$PWD/windows-cross"
        mkdir -p "$WINDOWS_CROSS_DIR"

        HOST_ARCH="$(uname -m)"
        case "$HOST_ARCH" in
            x86_64) LLVM_MINGW_ARCH="x86_64" ;;
            aarch64|arm64) LLVM_MINGW_ARCH="aarch64" ;;
            *)
                echo "Unsupported host architecture: $HOST_ARCH"
                exit 1
                ;;
        esac

        echo "Downloading llvm-mingw..."
        LLVM_MINGW_NAME="llvm-mingw-$LLVM_MINGW_VERSION-ucrt-ubuntu-22.04-$LLVM_MINGW_ARCH"
        wget -q "https://github.com/mstorsjo/llvm-mingw/releases/download/$LLVM_MINGW_VERSION/$LLVM_MINGW_NAME.tar.xz" -O "$WINDOWS_CROSS_DIR/llvm-mingw.tar.xz"
        mkdir -p "$WINDOWS_CROSS_DIR/llvm-mingw"
        tar xf "$WINDOWS_CROSS_DIR/llvm-mingw.tar.xz" -C "$WINDOWS_CROSS_DIR/llvm-mingw" --strip-components=1

        echo "Extracting MSYS2 packages..."
        python3 ci_scripts/msys2_sysroot.py "$WINDOWS_CROSS_DIR/pkgcache" "$WINDOWS_CROSS_DIR/sysroot" \
            "${WINDOWS_MSYS2_PACKAGES[@]}"

        source ci_scripts/windows_cross_env.sh

        # FFmpeg and curl are not MSYS2 packages: small prebuilt libraries, downloaded by the workflow
        # (windows-deps-dl/) or given with WINDOWS_DEPS_DIR, see ci_scripts/windows_deps.sh
        echo "Installing FFmpeg and curl..."
        ci_scripts/windows_deps.sh

        echo "Building for x86_64"
        DDB_MESON_ARGS="-Dgit_revision=$GIT_REVISION $DDB_MESON_ARGS" ci_scripts/windows_build.sh
        echo "Making zip packages"
        mv bin/release bin/deadbeef-x86_64 && (cd bin && zip -q -r deadbeef-$VERSION-windows-x86_64.zip deadbeef-x86_64/) && mv bin/deadbeef-x86_64 bin/release
        mv bin/debug bin/deadbeef-x86_64 && (cd bin && zip -q -r deadbeef-$VERSION-windows-x86_64_DEBUG.zip deadbeef-x86_64/) && mv bin/deadbeef-x86_64 bin/debug
    ;;
esac
