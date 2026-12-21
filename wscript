#
# Pebble wscript build configuration
#
# This file should be placed in the root of your watchface project.
# Usually no modifications are needed.
#
import os.path
import hashlib
import json

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def build(ctx):
    ctx.load('pebble_sdk')

    with open('phone/build.json') as manifest_file:
        phone_manifest = json.load(manifest_file)
    for filename, digest in phone_manifest['sources'].items():
        with open(filename, 'rb') as source_file:
            if hashlib.sha256(source_file.read()).hexdigest() != digest:
                ctx.fatal('Phone player is stale: run sh tools/build_phone.sh')
    with open('phone/config.html', 'rb') as config_file:
        if hashlib.sha256(config_file.read()).hexdigest() != phone_manifest['config_sha256']:
            ctx.fatal('Phone page is stale: run sh tools/build_phone.sh')

    with open('resources/data/demos.json') as demo_file:
        demos = json.load(demo_file)
    for group in demos.values():
        for filename, digest in group.items():
            with open(filename, 'rb') as source_file:
                if hashlib.sha256(source_file.read()).hexdigest() != digest:
                    ctx.fatal('Demos are stale: run python3 tools/build_demos.py')

    import subprocess,sys
    if subprocess.call([sys.executable, 'tools/build_ui_labels.py', '--check']):
        ctx.fatal('UI labels are stale: run python3 tools/build_ui_labels.py')

    if subprocess.call([sys.executable, 'tools/build_track_labels.py', '--check']):
        ctx.fatal('Track-label cache is stale: run tools/build_track_labels.py')

    with open('resources/data/blank.json') as blank_file:
        blank = json.load(blank_file)
    for group in blank.values():
        for filename, digest in group.items():
            with open(filename, 'rb') as source_file:
                if hashlib.sha256(source_file.read()).hexdigest() != digest:
                    ctx.fatal('Blank song is stale: run python3 tools/build_blank.py')

    build_worker = os.path.exists('worker_src')
    binaries = []

    cached_env = ctx.env
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.set_group(ctx.env.PLATFORM_NAME)
        ctx.env.append_unique('CFLAGS', ['-flto'])
        ctx.env.append_unique('LINKFLAGS', ['-flto'])
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_build(source=ctx.path.ant_glob('src/c/**/*.c'),
                      target=app_elf, bin_type='app', defines=['GROOVE_WATCH','GROOVE_WATCH_UI','GROOVE_RELEASE=\"'+json.load(open('package.json'))['version']+'\"'])

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(ctx.env.BUILD_DIR)
            binaries.append({'platform': platform, 'app_elf': app_elf,
                             'worker_elf': worker_elf})
            ctx.pbl_build(source=ctx.path.ant_glob('worker_src/c/**/*.c'),
                          target=worker_elf, bin_type='worker')
        else:
            binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = cached_env

    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries,
                   js=ctx.path.ant_glob(['src/pkjs/**/*.js',
                                         'src/pkjs/**/*.json']),
                   js_entry_file='src/pkjs/index.js')
