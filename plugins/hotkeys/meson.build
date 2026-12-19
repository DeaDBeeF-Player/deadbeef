if not build['hotkeys']
    subdir_done()
endif

shared_library('hotkeys',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    dependencies: [plugin_export['hotkeys'], shared_dep],
    override_options: ['c_std=c99'])
