"""Align DreamVoiceDB_speaker_and_tags.csv with the bundled Piper reader IDs."""
import csv
import json
from pathlib import Path
import sys

project=Path(__file__).resolve().parents[1]
android=project.parent/'app/src/main'
mapping=json.loads((project.parent/'coredata/voice/en_US-libritts-high.onnx.json').read_text())['speaker_id_map']
groups=(android/'res/raw/speakers.txt').read_text().strip()
with open(sys.argv[1],encoding='utf-8-sig',newline='') as source:
    # VCTK also has p-prefixed IDs. Only numeric LibriTTS-R IDs refer to these readers.
    ages={row['speaker_id']:row['age'] for row in csv.DictReader(source) if row['speaker_id'].isdigit()}
codes={'Teenager':'T','Adult':'A','Senior':'S','':'U'}
assert len(groups)==len(mapping)==904 and set(mapping.values())==set(range(904))
profiles=['']*len(mapping)
for reader,i in mapping.items():
    assert reader.startswith('p') and reader[1:].isdigit()
    profiles[i]=groups[i]+codes[ages.get(reader[1:],'')]
assert profiles[66]=='MA' and mapping['p5717']==66
for path in [android/'res/raw/voice_profiles.txt',project/'client/res/voice_profiles.txt']:
    path.write_bytes(''.join(profiles).encode('ascii'))
