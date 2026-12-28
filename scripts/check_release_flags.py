#!/usr/bin/env python3
"""Checks that a release build is optimized for speed (-O2 or -O3) and has no asserts (NDEBUG), in all targets.

    scripts/check_release_flags.py PATH...

PATH is a build folder of Meson (the commands in compile_commands.json are checked, but for the unit tests, which keep
their asserts), or an .xcodeproj (the Release settings of its targets are checked, needs macOS).
"""

import json
import os
import re
import subprocess
import sys

LEVELS = ('2', '3')


def check_meson(path):
    with open(os.path.join(path, 'compile_commands.json')) as f:
        commands = json.load(f)
    errors = {}
    for entry in commands:
        if entry['output'].startswith('Tests/') or not re.search(r'\.(c|cc|cpp|m|mm)$', entry['file']):
            continue
        target = entry['output'].split('.p/')[0]
        levels = re.findall(r'\s-O(\w*)', entry['command'])
        if not levels or levels[-1] not in LEVELS:
            errors[target] = 'the optimization level is "%s"' % (levels[-1] if levels else '')
        elif not re.search(r'\s"?-DNDEBUG\b', entry['command']):
            errors[target] = 'no NDEBUG'
    return len(commands), errors


def check_xcode(path):
    project = os.path.join(path, 'project.pbxproj')
    objects = json.loads(subprocess.check_output(['plutil', '-convert', 'json', '-o', '-', project]))['objects']

    def release_settings(item):
        for config in objects[item['buildConfigurationList']]['buildConfigurations']:
            if objects[config]['name'] == 'Release':
                return objects[config]['buildSettings']
        return {}

    def has_ndebug(definitions, inherited):
        if isinstance(definitions, str):
            definitions = definitions.split()
        return any(re.match(r'NDEBUG(=|$)', d) for d in definitions) or (inherited and '$(inherited)' in definitions)

    root = next(o for o in objects.values() if o['isa'] == 'PBXProject')
    defaults = release_settings(root)
    name = 'GCC_PREPROCESSOR_DEFINITIONS'
    project_ndebug = has_ndebug(defaults.get(name, []), False)
    errors = {}
    targets = [objects[t] for t in root['targets'] if objects[t]['isa'] == 'PBXNativeTarget']
    for target in targets:
        settings = release_settings(target)
        level = settings.get('GCC_OPTIMIZATION_LEVEL', defaults.get('GCC_OPTIMIZATION_LEVEL', 's'))
        # without a setting of its own the target has the one of the project
        ndebug = has_ndebug(settings.get(name, ['$(inherited)']), project_ndebug)
        for key in settings:
            if key.startswith(name + '['):  # of one architecture
                ndebug = ndebug and has_ndebug(settings[key], ndebug)
        if level not in LEVELS:
            errors[target['name']] = 'the optimization level is "%s"' % level
        elif not ndebug:
            errors[target['name']] = 'no NDEBUG'
    return len(targets), errors


failed = False
for path in sys.argv[1:]:
    is_xcode = path.rstrip('/').endswith('.xcodeproj')
    count, errors = check_xcode(path) if is_xcode else check_meson(path)
    if not count:
        errors[path] = 'nothing to check'
    for target in sorted(errors):
        print('%s: %s: %s' % (path, target, errors[target]), file=sys.stderr)
        failed = True
sys.exit(1 if failed else 0)
