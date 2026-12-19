#!/bin/bash
set -e

# This script does things needed after building deadbeef from source.
#
# The Windows build is cross-compiled, see ci_scripts/build.sh and ci_scripts/windows_cross_env.sh.
# The following environment variables are expected:
#   WINDOWS_CROSS_SYSROOT      - MSYS2 ucrt64 packages (same as MSYSTEM_PREFIX)
#   WINDOWS_CROSS_RUNTIME_BIN  - toolchain runtime DLLs (libc++.dll, libunwind.dll, ...)

if [ -z "$1" ]; then
	echo "windows_postbuild.sh"
	echo "Usage: $0 [deadbeef binary folder]"
	exit
fi

if [ -z "$WINDOWS_CROSS_SYSROOT" ] || [ -z "$WINDOWS_CROSS_RUNTIME_BIN" ]; then
	echo "WINDOWS_CROSS_SYSROOT and WINDOWS_CROSS_RUNTIME_BIN must be set, see ci_scripts/windows_cross_env.sh"
	exit 1
fi

# Create essential directories
mkdir -pv "$1/plugins"
mkdir -pv "$1/pixmaps"
mkdir -pv "$1/doc"
mkdir -pv "$1/share/themes"
mkdir -pv "$1/share/icons"
mkdir -pv "$1/config"
mkdir -pv "$1/lib"
mkdir -pv "$1/locale"

# Doc files
cp -v ChangeLog help.txt COPYING.GPLv2 COPYING.LGPLv2.1 about.txt translators.txt  "$1/doc/"

# Translations
for i in po/*.gmo ; do
	# Meson builds install the translations themselves, there are no .gmo files then
	[ -e "$i" ] || continue
	base=`basename $i .gmo`
	mkdir -pv "$1/locale/$base/LC_MESSAGES"
	cp -v "$i" "$1/locale/$base/LC_MESSAGES/deadbeef.mo"
done

# gdk_pixbuf libs
cp -R "$WINDOWS_CROSS_SYSROOT/lib/gdk-pixbuf-2.0" "$1/lib/"
rm -fv "$1"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*.a

# Libraries: collect the DLLs imported by deadbeef, the plugins and the pixbuf loaders, recursively.
# DLLs are looked up in the sysroot first, then in the toolchain runtime directory
# (libc++.dll, libunwind.dll). Everything else is expected to be provided by Windows.
queue=("$1/deadbeef.exe" "$1"/plugins/*.dll "$1"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll)
seen=" "
while [ ${#queue[@]} -gt 0 ]; do
	file="${queue[0]}"
	queue=("${queue[@]:1}")
	for dll in `x86_64-w64-mingw32-objdump -p "$file" | awk '/DLL Name:/ {print $3}'`; do
		case "$seen" in *" $dll "*) continue ;; esac
		seen="$seen$dll "
		for dir in "$WINDOWS_CROSS_SYSROOT/bin" "$WINDOWS_CROSS_RUNTIME_BIN"; do
			if [ -f "$dir/$dll" ]; then
				cp -v "$dir/$dll" "$1/"
				queue+=("$dir/$dll")
				break
			fi
		done
	done
done

# openssl is loaded dynamically by curl
cp -v "$WINDOWS_CROSS_SYSROOT"/bin/libssl*.dll "$WINDOWS_CROSS_SYSROOT"/bin/libcrypto*.dll "$1/"

# Clean up
rm -fv "$1"/plugins/*.lib
rm -fv "$1"/*.lib
# installed by Meson, not part of the application: import libraries and the plugin API headers
rm -fv "$1"/plugins/*.dll.a
rm -rf "$1/include"

# gtk2 theme
mkdir -pv "$1/lib/gtk-2.0/2.10.0/engines"

cp -R "$WINDOWS_CROSS_SYSROOT/share/themes/MS-Windows" "$1/share/themes/"
cp -R "$WINDOWS_CROSS_SYSROOT/lib/gtk-2.0/2.10.0/engines/libwimp.dll" "$1/lib/gtk-2.0/2.10.0/engines"

mkdir -pv "$1/etc/gtk-2.0"
touch "$1/etc/gtk-2.0/settings.ini"
echo -e "[Settings]\r\ngtk-theme-name = MS-Windows\n" > "$1/etc/gtk-2.0/settings.ini"

# gtk3 misc
mkdir -pv "$1/etc/gtk-3.0"
touch "$1/etc/gtk-3.0/settings.ini"
echo -e "[Settings]\r\ngtk-theme-name = Windows-10\r\ngtk-icon-theme-name = Windows-10-Icons" > "$1/etc/gtk-3.0/settings.ini"

cp -R "$WINDOWS_CROSS_SYSROOT/share/icons/hicolor" "$1/share/icons/"
cp -R "$WINDOWS_CROSS_SYSROOT/share/glib-2.0" "$1/share/"

# MSYS2 compiles the schemas in a pacman hook, which doesn't run when extracting the packages
glib-compile-schemas "$1/share/glib-2.0/schemas"

# Windows-10 theme and icons can be obtained from https://github.com/B00merang-Project/Windows-10 and https://github.com/B00merang-Project/Windows-10-Icons)
# They are copied by ci_scripts/build.sh

# Adwaita is not necessary anymore

echo "output_plugin PortAudio output plugin" > "$1/config/config"
echo "gui_plugin GTK3" >> "$1/config/config"

# ca-certs

mkdir -p "$1/share/ssl"
cp -R "$WINDOWS_CROSS_SYSROOT/etc/ssl/certs" "$1/share/ssl/"
