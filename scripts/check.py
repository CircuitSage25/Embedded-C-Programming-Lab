"""Check the measured run against the published result and exercise the checker."""
from pathlib import Path
import re
import subprocess as sp
from tempfile import TemporaryDirectory

readme = Path('README.md').read_text()
for link in re.findall(r'\]\(([^)]+)\)', readme):
    if not link.startswith(('https://', '#')):
        assert Path(link).is_file(), link
for image in ('simulation.png', 'gtkwave.png'):
    assert (Path('results') / image).read_bytes().startswith(b'\x89PNG')
assert Path('build/trace.vcd').stat().st_size > 300
assert Path('build/summary.txt').read_bytes() == Path('results/summary.txt').read_bytes()

# Deliberately shorten qualification in a temporary build. The brief tap must
# now cause a false press, which the unchanged simulator harness must reject.
with TemporaryDirectory() as directory:
    work = Path(directory)
    (work / 'build').mkdir()
    source = Path('src/main.c').read_text()
    (work / 'test.c').write_text(source.replace('STABLE_MS = 5', 'STABLE_MS = 1'))
    sp.run(['avr-gcc','-mmcu=atmega328p','-DF_CPU=16000000UL','-Os','-std=gnu11',
            'test.c','-o','bad.elf'], cwd=work, check=True)
    bad = sp.run([Path('build/board').resolve(),'bad.elf'], cwd=work, stdout=sp.PIPE,
                 stderr=sp.STDOUT, text=True, timeout=10)
    assert bad.returncode and 'FAIL extra press' in bad.stdout, bad.stdout
print('PASS premature button acceptance detected')
print('PASS local links, trace and published summary')
