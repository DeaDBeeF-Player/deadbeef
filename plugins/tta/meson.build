if not build['tta']
    subdir_done()
endif

shared_library('tta',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libtta/*.c', check: true).stdout().split()),
    files('../../shared/tagpriority.c'),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('libtta'), ddb_inc],
    dependencies: plugin_export['tta'],
    override_options: ['c_std=c99'])
