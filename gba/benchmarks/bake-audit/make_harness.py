#!/usr/bin/env python3
"""Build a host-only bake observer; never edit or rebuild the game ROM."""
import argparse
import json
import pathlib
import shlex
import shutil
import subprocess


def once(text, old, new):
    if text.count(old) != 1:
        raise RuntimeError(f"Expected one stable harness anchor: {old!r}")
    return text.replace(old, new)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--repo', type=pathlib.Path, required=True)
    parser.add_argument('--output', type=pathlib.Path, required=True)
    parser.add_argument('--cc', default='cc')
    parser.add_argument('--prepare-only', action='store_true')
    args = parser.parse_args()
    root, out = args.repo.resolve(), args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    cc = shlex.split(args.cc)
    probe = out / 'layout.c'
    probe.write_text('#include <stdio.h>\n#include "studio_int.h"\n'
                     'int main(void) { printf("{\\\"song_bytes\\\":%u,\\\"easy_bytes\\\":%u}\\n",'
                     '(unsigned)sizeof(DoomoSong),(unsigned)sizeof(StEasy)); return 0; }\n')
    subprocess.run(cc + ['-std=c99', '-DDOOMO_PLATFORM_GBA', '-I' + str(root / 'core/include'),
                        '-I' + str(root / 'core/src'), str(probe), '-o', str(out / 'layout')], check=True)
    layout = json.loads(subprocess.check_output([str(out / 'layout')], text=True))
    (out / 'layout.json').write_text(json.dumps(layout, indent=2) + '\n')
    source = (root / 'gba/harness/harness.c').read_text()
    source = once(source, 'static void run_frame(void);\n', '#include "audit_hook.h"\nstatic void run_frame(void);\n')
    source = once(source, '    core->runFrame(core);\n',
                  '    if (ba.enabled) bake_audit_run_frame(); else core->runFrame(core);\n')
    if source.count('core->runLoop(core);') != 2:
        raise RuntimeError('Unexpected number of harness runLoop call sites')
    source = source.replace('core->runLoop(core);',
                            'if (ba.enabled) bake_audit_run_loop(); else core->runLoop(core);')
    source = once(source, '        if (sscanf(line, "%lx %c %127s", &a, &t, name) != 3) continue;\n',
                  '        if (sscanf(line, "%lx %c %127s", &a, &t, name) != 3) continue;\n'
                  '        bake_audit_nm((uint32_t)a, t, name);\n')
    source = once(source, '        if (!strcmp(argv[0], "wait") && argc >= 2) {\n',
                  '        if (!strcmp(argv[0], "bake-audit")) {\n'
                  '            if (argc == 3 && !strcmp(argv[1], "begin")) bake_audit_begin(argv[2]);\n'
                  '            else if (argc == 2 && !strcmp(argv[1], "end")) bake_audit_end();\n'
                  '            else bake_audit_error("usage: bake-audit begin LABEL | end");\n'
                  '        } else if (!strcmp(argv[0], "wait") && argc >= 2) {\n')
    source = once(source, '    if (failed) rc = 1;\n',
                  '    if (ba.enabled) { bake_audit_error("unterminated audit window"); bake_audit_end(); }\n'
                  '    if (failed) rc = 1;\n')
    (out / 'harness.c').write_text(source)
    shutil.copyfile(pathlib.Path(__file__).with_name('audit_hook.h'), out / 'audit_hook.h')
    command = cc + ['-std=gnu99', '-O2', '-g', '-Wall', '-Wextra', '-Werror',
                    f'-DSTUDIO_AUDIT_SONG_BYTES={layout["song_bytes"]}',
                    f'-DSTUDIO_AUDIT_EZ_BYTES={layout["easy_bytes"]}',
                    '-I' + str(root / 'gba/harness'), str(out / 'harness.c'),
                    str(root / 'gba/harness/png.c'), '-lmgba', '-o', str(out / 'harness')]
    (out / 'build-command.json').write_text(json.dumps(command, indent=2) + '\n')
    if not args.prepare_only:
        subprocess.run(command, check=True)
    print(json.dumps({'layout': layout, 'harness': str(out / 'harness'), 'prepared_only': args.prepare_only}))


if __name__ == '__main__':
    main()
