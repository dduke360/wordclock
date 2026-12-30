#!/usr/bin/env python3
"""Every minute of the day in German (both styles) and English against sentences written here, apart from the
grid code. Run: python3 test/test_times.py (needs a C++17 compiler)."""
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).parent
DE = 'ZWÖLF EINS ZWEI DREI VIER FÜNF SECHS SIEBEN ACHT NEUN ZEHN ELF'.split()
EN = 'TWELVE ONE TWO THREE FOUR FIVE SIX SEVEN EIGHT NINE TEN ELEVEN'.split()
# Five-minute step -> words, {0} the running hour, {1} the coming one.
GERMAN = ['{0} UHR', 'FÜNF NACH {0}', 'ZEHN NACH {0}', 'VIERTEL NACH {0}', 'ZWANZIG NACH {0}', 'FÜNF VOR HALB {1}',
          'HALB {1}', 'FÜNF NACH HALB {1}', 'ZWANZIG VOR {1}', 'VIERTEL VOR {1}', 'ZEHN VOR {1}', 'FÜNF VOR {1}']
SOUTH = GERMAN[:3] + ['VIERTEL {1}'] + GERMAN[4:9] + ['DREIVIERTEL {1}'] + GERMAN[10:]
ENGLISH = ['{0} OCLOCK', 'FIVE PAST {0}', 'TEN PAST {0}', 'A QUARTER PAST {0}', 'TWENTY PAST {0}',
           'TWENTY FIVE PAST {0}', 'HALF PAST {0}', 'TWENTY FIVE TO {1}', 'TWENTY TO {1}', 'A QUARTER TO {1}',
           'TEN TO {1}', 'FIVE TO {1}']


def expected(mode, hour, minute):
    names = EN if mode == 'en' else DE
    words = {'de': GERMAN, 'de-south': SOUTH, 'en': ENGLISH}[mode][minute // 5]
    now, coming = names[hour % 12], names[(hour + 1) % 12]
    if mode != 'en' and minute < 5 and now == 'EINS':
        now = 'EIN'
    return ('IT IS ' if mode == 'en' else 'ES IST ') + words.format(now, coming)


def squeeze(sentence):
    # On the glass "TWENTY FIVE" stands side by side in one row and reads as one run; "ZEHN NEUN" never does.
    return sentence.replace(' ', '')


with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'host'
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O1', str(HERE / 'host.cpp'), '-o', str(exe)],
                   check=True)
    lines = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.splitlines()

assert len(lines) == 3 * 24 * 60 * 2, len(lines)
bad = []
for line in lines:
    mode, hour, minute, sun, shown, dots, sun_word = line.split('|')
    hour, minute, sun = int(hour), int(minute), int(sun)
    want = expected(mode, hour, minute)
    want_sun = ('SUN' if mode == 'en' else 'SONNE') if sun else ''
    if squeeze(shown) != squeeze(want) or int(dots) != minute % 5 or sun_word != want_sun:
        bad.append(f'{mode} {hour:02}:{minute:02}: {shown!r} != {want!r} dots={dots} sun={sun_word!r}')
    # Words may touch on the glass, never be split: every gap shown is a gap of the sentence.
    cuts = lambda s: {len(''.join(s.split()[:i])) for i in range(1, len(s.split()))}
    if not cuts(shown) <= cuts(want):
        bad.append(f'{mode} {hour:02}:{minute:02}: word split in {shown!r}')
for b in bad[:20]:
    print(b)
assert not bad, f'{len(bad)} wrong'
print(f'ok: {len(lines)} faces (3 modes x 24 h x 60 min x sun off/on)')
