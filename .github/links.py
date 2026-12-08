#!/usr/bin/env python3
"""Every relative link in the Markdown files points to something that
exists (make check; the same script as pc1211's tools/links.py).

    python3 .github/links.py [FOLDER]   default: the repository

Reads the .md files git tracks under FOLDER. A link is `[text](target)`
outside code blocks and code spans; web links (`scheme:`) and anchors
alone (`#...`) are not checked, and a target's own anchor is ignored.
A target starting with `/` is from the repository's root.
"""
import os
import re
import subprocess
import sys
from urllib.parse import unquote

LINK = re.compile(r'\[[^\]]*\]\(<?([^)\s>]+)>?(?:\s+"[^"]*")?\)')
CODE = re.compile(r'`[^`]*`')


def tracked_md(folder):
    out = subprocess.run(['git', 'ls-files', '-z', '--', '*.md'], cwd=folder,
                         capture_output=True, check=True).stdout
    return [os.path.join(folder, p) for p in out.decode().split('\0') if p]


def broken(path, root):
    fence = False
    with open(path, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            if line.lstrip().startswith(('```', '~~~')):
                fence = not fence
                continue
            if fence:
                continue
            for target in LINK.findall(CODE.sub('', line)):
                if re.match(r'[a-zA-Z][a-zA-Z0-9+.-]*:', target) or \
                        target.startswith('#'):
                    continue
                t = unquote(target.split('#', 1)[0])
                base = root if t.startswith('/') else os.path.dirname(path)
                if not os.path.exists(os.path.join(base, t.lstrip('/'))):
                    yield n, target


def main(argv):
    folder = os.path.abspath(argv[0] if argv else
                             os.path.join(os.path.dirname(__file__), '..'))
    root = subprocess.run(['git', 'rev-parse', '--show-toplevel'], cwd=folder,
                          capture_output=True, text=True,
                          check=True).stdout.strip()
    files = tracked_md(folder)
    bad = 0
    for path in files:
        for n, target in broken(path, root):
            bad += 1
            print('%s:%d: %s' % (os.path.relpath(path, folder), n, target))
    print('%d Markdown files, %d broken links' % (len(files), bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
