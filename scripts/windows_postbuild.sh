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
# No config folder: it would make the package portable, and the player would keep its configuration there instead of in
# %APPDATA%\deadbeef, see src/main.c. There is no default configuration: the default plugins are compiled in, see
# shared/default_plugins.h.
mkdir -pv "$1/lib"

# The GTK UI is optional (-Dgtk2, -Dgtk3 of Meson, off in ci_scripts/windows_build.sh): its files are only copied
# when it was built.
have_gtk=0
if compgen -G "$1/plugins/ddb_gui_GTK*.dll" > /dev/null; then
	have_gtk=1
fi
# Plugins of the GTK UI (lyrics_gtk3 and so on) are only built together with it
if [ $have_gtk = 0 ] && compgen -G "$1/plugins/*_gtk*.dll" > /dev/null; then
	echo "GTK plugins found without a GTK UI plugin:" "$1"/plugins/*_gtk*.dll
	exit 1
fi

# Doc files
cp -v ChangeLog help.txt COPYING.GPLv2 COPYING.LGPLv2.1 about.txt translators.txt  "$1/doc/"

# Libraries: collect the DLLs imported by deadbeef, the plugins and the pixbuf loaders, recursively.
# DLLs are looked up in the sysroot first, then in the toolchain runtime directory
# (libc++.dll, libunwind.dll). Everything else is expected to be provided by Windows.
queue=("$1/deadbeef.exe" "$1"/plugins/*.dll)
if [ $have_gtk = 1 ]; then
	# gdk_pixbuf libs
	mkdir -pv "$1/share/themes" "$1/share/icons"
	cp -R "$WINDOWS_CROSS_SYSROOT/lib/gdk-pixbuf-2.0" "$1/lib/"
	rm -fv "$1"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*.a
	queue+=("$1"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll)
fi
if [ -f "$1/libapekitten.dll" ]; then
	# (CocoaUI, -Dcocoaui_windows=enabled)
	queue+=("$1/libapekitten.dll")
fi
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
				if [ "$dir" = "$WINDOWS_CROSS_RUNTIME_BIN" ]; then
					# the toolchain has them with debug information
					x86_64-w64-mingw32-strip "$1/$dll"
				fi
				queue+=("$dir/$dll")
				break
			fi
		done
	done
done

# curl has to be the one of ci_scripts/windows_deps.sh, which uses the TLS and the certificates of Windows. The one of
# MSYS2 needs OpenSSL and a certificate file, which isn't in the package: no https address would work.
if [ -f "$1/libcurl-4.dll" ] && ! x86_64-w64-mingw32-objdump -p "$1/libcurl-4.dll" | grep -qi 'DLL Name: crypt32.dll'; then
	echo "libcurl-4.dll doesn't use the TLS of Windows, run ci_scripts/windows_deps.sh" >&2
	exit 1
fi
if [ -f "$1/libssl-4-x64.dll" ]; then
	echo "OpenSSL is in the package, but nothing should need it" >&2
	exit 1
fi

# Clean up
# installed by Meson, not part of the application: import libraries and the plugin API headers
rm -fv "$1"/plugins/*.dll.a "$1"/*.dll.a
rm -rf "$1/include"

if [ $have_gtk = 1 ]; then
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
	# They are copied by ci_scripts/build.sh when the GTK UI is built

	# Adwaita is not necessary anymore
fi
