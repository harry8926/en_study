"""Generate offline speaker labels from Parler-TTS Parquet splits and AISHELL-3 spk-info.txt."""
from collections import Counter
import json
from pathlib import Path
import sys
import duckdb

project = Path(__file__).resolve().parents[1]
android = project.parent / 'app/src/main'
source = Path(sys.argv[1])
rows = duckdb.execute('SELECT DISTINCT speaker_id, accent FROM read_parquet(?)',
                      [str(source / '*.parquet')]).fetchall()
tags = {}
for reader, label in rows:
    if not label or label.lower() in ('unindentified', 'unidentified', 'unknown'):
        continue
    tags.setdefault(str(reader), set()).add(label.title())
mapping = json.loads((project.parent / 'coredata/voice/en_US-libritts-high.onnx.json').read_text())['speaker_id_map']
assert sorted(mapping.values()) == list(range(904))
english = ['Unknown'] * len(mapping)
for key, index in mapping.items():
    assert key.startswith('p') and key[1:].isdigit()
    labels = tags.get(key[1:], set())
    if len(labels) == 1:
        english[index] = next(iter(labels))
zh = {}
for line in (source / 'spk-info.txt').read_text().splitlines():
    if line.startswith('SSB'):
        name, _, _, region = line.split()
        zh[name] = {'north':'Northern', 'south':'Southern', 'others':'Other'}[region]
speakers = (project.parent / 'coredata/zh/multi/speakers.txt').read_text().splitlines()
assert len(set(speakers)) == len(speakers) == 174
mandarin = [zh.get(name,'Unknown') for name in speakers]
credits = [
    '# English: derived speaker-level tags, Parler-TTS (CC BY 4.0, https://creativecommons.org/licenses/by/4.0/)',
    '# https://huggingface.co/datasets/parler-tts/libritts-r-filtered-speaker-descriptions/tree/0ffbb79e07eaea6d9b191ac93a430f9264b3131d',
    '# Mandarin: adapted region labels from AISHELL-3, Beijing Shell Shell Technology Co., Ltd.',
    '# https://huggingface.co/datasets/AISHELL/AISHELL-3/blob/main/spk-info.txt',
    '# https://www.apache.org/licenses/LICENSE-2.0',
]
assert english.count('Unknown') == 149 and english[66] == 'Unknown'
for path in [android/'res/raw/voice_accents.txt', project/'client/res/voice_accents.txt']:
    path.write_bytes(('\n'.join(english + mandarin + credits)+'\n').encode('ascii'))
print(Counter(english), Counter(mandarin))
