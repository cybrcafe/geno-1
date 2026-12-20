#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the standalone emulator image using the GENO-1 product setting.
No connection to an instrument. Never install, flash or publish.
"""
from pathlib import Path
import argparse, hashlib, os, shutil, subprocess, tempfile, sys

ROOT = Path(__file__).resolve().parent
PIN = '999d5fa1482644dd336a53b0327edabd1b63f027'
ORIGIN = 'https://github.com/joakimeriksson/fm1-dock.git'
cli = argparse.ArgumentParser(description=__doc__)
cli.add_argument('--release','--prerelease',dest='prerelease',action='store_true',help='Reproduce the private v19 Symbiote candidate with its five-digit test identity. Never use this ID to identify an instrument automatically.')
package = cli.parse_args().prerelease
out = ROOT / 'out' 
out.mkdir(exist_ok=True)
repo = os.environ.get('DOCK_REPO') or ORIGIN
if Path(repo).is_dir():
    repo = str(Path(repo).resolve())
with tempfile.TemporaryDirectory(prefix='geno1-') as work:
    d = Path(work) / 'dock'
    subprocess.run(['git', 'clone', '--quiet', '--no-checkout', '--', repo, d], check=True)
    subprocess.run(['git', '-C', d, 'checkout', '--quiet', '--detach', PIN], check=True)
    # GENO-1 project product name per the platform's MAKE-IT-YOURS, section 3.
    # The CLI, update loader, board and deployment checks keep their original constraints.
    patch = ROOT / 'docs' / 'identity.patch'
    if hashlib.sha256(patch.read_bytes()).hexdigest() != '2bec859db6a66a2c2e177cf63e528e7818aa526a88228c8a702d23603b6bfd31':
        raise SystemExit('Product settings differ from the release')
    subprocess.run(['git','apply','--check',patch],cwd=d,check=True)
    subprocess.run(['git','apply',patch],cwd=d,check=True)
    for path in sorted((ROOT / 'dock').rglob('*')):
        if not path.is_file() or '__pycache__' in path.parts:
            continue
        rel = path.relative_to(ROOT / 'dock')
        if path.read_bytes() != (d / rel).read_bytes():
            raise SystemExit(f'Pinned platform source mismatch at {rel}')
    shutil.copytree(ROOT / 'modules' / 'geno1', d / 'modules' / 'geno1')
    args = ['bash', 'build.sh', '--board', 'fm1', '--only', '--modules', 'geno1,ble',
            '--first', '--app-name', 'GENO-1', '--release', '0.9-parts-test', '--no-package']
    if package:
        if not os.environ.get('AC79_SDK'):
            raise SystemExit('Set AC79_SDK to the pinned AC79 SDK root')
        sys.path.insert(0, str(d / 'tools'))
        import build as upstream
        for rel, expected in upstream.SDK_SHA256.items():
            if hashlib.sha256(upstream.fm1pkg_make.sdk_file(rel)).hexdigest() != expected:
                raise SystemExit('Mismatched SDK input ' + rel)
        args = args[:-1]  # remove the no-package option for an explicit prerelease build
    subprocess.run(args, cwd=d, check=True)
    if package:
        f = d / 'build/fm1-dock-0.9-parts-test.fwsc'
        digest = hashlib.sha256(f.read_bytes()).hexdigest()
        if digest != '8fe1484972f6ff585fbcf5bb260f9836ae51d2f47ebd0f2be98cccb94ff6fadd':
            raise SystemExit('Different output (do not redistribute as the release): ' + digest)
        print('Verified', digest)
        shutil.copyfile(f, out / 'GENO-1-v19-Symbiote-private.fwsc')
        shutil.copyfile(ROOT / 'NOTICES.txt',out / 'NOTICES.txt')
    for name in ['fm1-dock_xip.bin', 'modules/geno1/module.syms', 'fm1-dock.syms']:
        src = d / 'build' / name
        dest = out / src.name
        shutil.copyfile(src, dest)
        print(dest.name, hashlib.sha256(dest.read_bytes()).hexdigest())
