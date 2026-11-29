#!/usr/bin/env python3
from pathlib import Path
import ast,os,subprocess
root=Path(__file__).resolve().parents[1];out=root/'build/tests';out.mkdir(parents=True,exist_ok=True)
for source in sorted((root/'tests').glob('*_test.c')):
 binary=out/source.stem;subprocess.run([os.environ.get('CC','cc'),'-O1',str(source),'-o',str(binary)],check=True);subprocess.run([str(binary)],check=True,cwd=root)
for path in [*root.glob('scripts/*.py'),*root.glob('tools/*.py')]:ast.parse(path.read_text(),filename=str(path))
for path in [*root.glob('scripts/*.sh'),*root.glob('runtime/lab/*.sh')]:subprocess.run(['sh','-n',str(path)],check=True)
subprocess.run(['python3',str(root/'tests/aios_runtime_test.py')],check=True,cwd=root)
print('Host tests and Python/shell syntax passed. Hardware was not accessed.')
