# Builds the plugin with Meson. See README.md.
#
#     meson setup build/meson
#     meson compile -C build/meson
#     meson install -C build/meson     copy it to the plugin folder of the user

project('localized_ui_plugin', 'c',
    version: '1.0',
    meson_version: '>=1.1',
    default_options: ['c_std=c99', 'buildtype=release', 'warning_level=1'])

# The languages in the folder po
languages = ['de']

root = meson.project_source_root()
deadbeef_include = root / get_option('deadbeef_include')
tinytext = root / get_option('tinytext')

# The translations of all languages as a C file. Needs Python 3, and msgfmt of gettext
po_files = []
foreach language : languages
    po_files += files('po' / language + '.po')
endforeach
translations = custom_target('translations',
    input: po_files,
    output: 'translations.c',
    command: [
        find_program('python3', 'python'), files(tinytext / 'tools/tinytext_table.py'),
        '--msgfmt', find_program('msgfmt'), '--name', 'plugin_translations', '-o', '@OUTPUT@', '@INPUT@',
    ])

extension = 'so'
plugin_dir = '~/.local/lib/deadbeef'
platform_flags = []
dependencies = []
if host_machine.system() == 'darwin'
    extension = 'dylib'
    plugin_dir = '~/Library/Application Support/Deadbeef/Plugins'
    platform_flags = ['-arch', 'arm64', '-arch', 'x86_64', '-mmacosx-version-min=12.0']
    # tinytext needs it, to ask the system for the languages of the user
    dependencies += dependency('CoreFoundation')
elif host_machine.system() == 'windows'
    extension = 'dll'
    plugin_dir = '~/AppData/Roaming/deadbeef/plugins'
endif
if get_option('plugin_dir') != ''
    plugin_dir = get_option('plugin_dir')
endif

# TINYTEXT_STATIC hides the functions of tinytext in the plugin: the player has its own copy
shared_module('localized_ui_plugin',
    'localized_ui_plugin.c',
    translations,
    files(
        tinytext / 'src/language.c',
        tinytext / 'src/mo.c',
        tinytext / 'src/plural.c',
        tinytext / 'src/tinytext.c',
    ),
    c_args: ['-DTINYTEXT_STATIC', '-I' + deadbeef_include, '-I' + tinytext / 'src'] + platform_flags,
    link_args: platform_flags,
    dependencies: dependencies,
    name_prefix: '',
    name_suffix: extension,
    install: true,
    install_dir: import('fs').expanduser(plugin_dir))
