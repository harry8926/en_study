"""Generate offline reading indexes from the eSpeak NG sources bundled with Android."""
from pathlib import Path
import re, struct, unicodedata, zipfile

root = Path(__file__).resolve().parent
archive = zipfile.ZipFile(root.parent/'app/native/ipa/espeak-ng.zip')
def rows(name):
    path = next(p for p in archive.namelist() if p.endswith('/dictsource/'+name))
    for raw in archive.read(path).decode('utf8').splitlines():
        yield raw.split('//')[0].strip()

def save(lang, entries):
    # 65,537 little-endian offsets, followed by length-prefixed UTF-8 pairs.
    buckets = [bytearray() for _ in range(65536)]
    for key, value in entries.items():
        word, reading = key.encode(), value.encode()
        h = 0
        for c in word:
            h = (h * 31 + c) & 65535
        buckets[h].extend(bytes([len(word),len(reading)])+word+reading)
    with (root.parent/'coredata'/lang/'readings.idx').open('wb') as out:
        offset = 65537*4
        for b in buckets+[b'']:
            out.write(struct.pack('<I',offset))
            offset += len(b)
        for b in buckets:
            out.write(b)
    print(lang,len(entries),offset)

def tone(match):
    s = match[1].replace('u:', 'ü').replace('v','ü')
    n = int(match[2])
    if not 1<=n<=4: return s
    vowels = [i for i,c in enumerate(s) if c in 'aeiouü']
    if not vowels: return s
    i = next((s.index(v) for v in ['a','e','ou'] if v in s),vowels[-1])
    return unicodedata.normalize('NFC',s[:i+1]+'\u0304\u0301\u030c\u0300'[n-1]+s[i+1:])

zh = {}
for src in ('extra/cmn_listx','cmn_list'):
    for row in rows(src):
        pair = re.fullmatch(r'(\([^)]*\)|[㐀-鿿])\s+([a-zü:0-5]+)',row)
        if not pair: continue
        key = pair[1].strip('()').replace(' ','')
        syllables = list(re.finditer(r'([a-zü:]+)([0-5])',pair[2]))
        if len(key)==len(syllables) and len(key)<=10:
            zh[key]=' '.join(map(tone,syllables))
save('zh',zh)

ru = {}
vowels = 'аеёиоуыэюя'
for src in ('extra/ru_listx','ru_list'):
    for row in rows(src):
        pair = re.fullmatch(r'([а-яё]+)\s+\$(\d+)',row)
        if not pair: continue
        word, stress = pair[1],int(pair[2])
        positions = [i for i,c in enumerate(word) if c in vowels]
        if len(positions)>1 and 0<stress<=len(positions):
            ru[word]=str(positions[stress-1]+1)
# Common lesson words whose regular pronunciation is implicit in eSpeak rules.
for marked in 'приве́т сего́дня моя́ спаси́бо пожа́луйста хорошо́ добро́ добро́е у́тро до́брый ве́чер росси́я москва́ ру́сский язы́к учу́ изуча́ю меня́ зову́ тебя́ како́й'.split():
    ru[marked.replace('́','')]=str(marked.index('́'))
save('ru',ru)
