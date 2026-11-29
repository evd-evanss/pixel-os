"""Linux integration: real fork/seccomp/IPC, temporary documents, no model/network."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
if sys.platform != 'linux':
    print('SKIP: AIOS sandbox execution requires Linux; ARM64 build is separate')
    raise SystemExit(0)
exe = root / 'build/tests/aios-run'
subprocess.run([os.environ.get('CC', 'cc'), '-O1', str(root/'src/aios_runtime.c'), '-o', str(exe)], check=True)
with tempfile.TemporaryDirectory(prefix='aios-runtime-') as directory:
    base = Path(directory)
    documents = base/'documents'
    documents.mkdir()
    (documents/'chosen.txt').write_text('Texto autorizado: ação.\n')
    (documents/'other.txt').write_text('Este texto não pode entrar na nota.')
    job = base/'job'
    job.mkdir(mode=0o700)
    result = subprocess.run([str(exe), 'document', str(documents), str(job), 'chosen.txt'], timeout=20)
    status = (job/'status.txt').read_text()
    assert result.returncode == 0 and status.startswith('CONCLUIDA\n'), status
    audit = [json.loads(line) for line in (job/'audit.jsonl').read_text().splitlines()]
    assert [call['tool'] for call in audit] == ['documents.read', 'notes.create']
    assert all(call['ok'] for call in audit)
    notes = list((documents/'AIOS').glob('*.txt'))
    assert len(notes) == 1
    note = notes[0].read_text()
    assert 'SEM MODELO DE IA' in note and 'ação' in note and 'Este texto' not in note
    assert not list((documents/'AIOS').glob('.*.pending'))
    # Symlinks to an ungranted file must fail even if the path string was granted.
    (documents/'link.txt').symlink_to(documents/'other.txt')
    job2 = base/'job2'
    job2.mkdir(mode=0o700)
    result = subprocess.run([str(exe), 'document', str(documents), str(job2), 'link.txt'], timeout=20)
    assert result.returncode != 0
    assert (job2/'status.txt').read_text().startswith('FALHOU\n')
    assert len(list((documents/'AIOS').glob('*.txt'))) == 1
    # Reusing a job is rejected before any tool runs a second time.
    result = subprocess.run([str(exe), 'document', str(documents), str(job), 'chosen.txt'], timeout=20)
    assert result.returncode != 0
    assert len(list((documents/'AIOS').glob('*.txt'))) == 1
print('PASS: Linux sandbox startup checks, scoped IPC workflow, audit, note publication and symlink denial')
