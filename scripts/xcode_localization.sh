#!/bin/sh
# Xcode build phase of the application: makes Resources/locale/<language>/LC_MESSAGES/deadbeef.mo from po/*.po, and adds
# the languages to Info.plist (the texts of macOS itself, such as file panels, stay English without that).
#
# msgfmt is a part of gettext (brew install gettext). Without it the application is built in English, with a warning;
# with the build setting REQUIRE_LOCALIZATION=YES, which CI and release builds use, that is an error.

set -e

po="$SRCROOT/../po"
resources="$TARGET_BUILD_DIR/$UNLOCALIZED_RESOURCES_FOLDER_PATH"
plist="$TARGET_BUILD_DIR/$INFOPLIST_PATH"

# Xcode does not have the PATH of the user's shell
PATH="$PATH:/opt/homebrew/bin:/usr/local/bin:/opt/homebrew/opt/gettext/bin:/usr/local/opt/gettext/bin:/opt/local/bin"

if ! command -v msgfmt > /dev/null; then
    if [ "$REQUIRE_LOCALIZATION" = YES ]; then
        echo "error: msgfmt not found, the translations cannot be built (brew install gettext)"
        exit 1
    fi
    echo "warning: msgfmt not found, building without translations (brew install gettext)"
    exit 0
fi

languages=$(grep -v '^#' "$po/LINGUAS")

# Catalogs of languages which don't exist anymore
for folder in "$resources/locale"/*; do
    [ -d "$folder" ] || continue
    language=$(basename "$folder")
    if ! echo "$languages" | grep -qxF "$language"; then
        rm -rf "$folder"
    fi
done

for language in $languages; do
    folder="$resources/locale/$language/LC_MESSAGES"
    if [ "$folder/deadbeef.mo" -nt "$po/$language.po" ]; then
        continue
    fi
    mkdir -p "$folder"
    msgfmt -o "$folder/deadbeef.mo" "$po/$language.po"
done

# The names of the languages as Apple has them: zh-Hans, sr-Latn, pt-BR
declared=$(echo "$languages" | sed -e 's/^zh_CN$/zh-Hans/; s/^zh_TW$/zh-Hant/; s/@latin$/-Latn/; s/_/-/; s/.*/"&"/' | paste -s -d , -)
json="[\"en\",$declared]"
if [ "$(plutil -extract CFBundleLocalizations json -o - "$plist" 2> /dev/null)" != "$json" ]; then
    plutil -replace CFBundleLocalizations -json "$json" "$plist"
fi
