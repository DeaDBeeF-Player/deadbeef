# The translations, with Meson's i18n module. What it cannot do is in scripts/i18n_sources.py: translation/plugins.c
# and the list of source files, POTFILES.in.

i18n_sources = files('../scripts/i18n_sources.py')

# Changes translation/plugins.c and POTFILES.in in the source folder; run it before deadbeef-pot or -update-po
run_target('deadbeef-sources', command: [python3, i18n_sources, 'update'])

test('potfiles', python3, args: [i18n_sources, 'check'])
test('i18n-sources', python3, args: files('../scripts/i18n_sources_test.py'))

# The .mo files, and the deadbeef-pot and deadbeef-update-po targets (which write into the source folder)
if nls
    # the module only warns and skips everything without msgfmt
    find_program('msgfmt')
    i18n = import('i18n')
    i18n.gettext('deadbeef',
        preset: 'glib',
        install_dir: ddb_localedir,
        # keywords and format flags which the preset lacks (it has _, N_ and C_)
        args: [
            '--keyword=P_:1,2',
            '--flag=g_scanner_error:2:c-format',
            '--flag=g_scanner_warn:2:c-format',
        ])
endif
