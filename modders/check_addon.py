#!/usr/bin/env python3
"""Checks a mod that adds pieces to the Steel Building Kit.   python check_addon.py mods\\your_mod
Needs Python 3.11 or newer and kit_pieces.csv beside this file."""
import csv, os, re, struct, sys
try: import tomllib
except ImportError: sys.exit("Python 3.11 or newer is needed")
KEYS = {'piece': {'id': str, 'title': str, 'kg': (int, float), 'ends': list, 'box': list, 'same': int, 'reach': (int, float), 'eyes': list, 'corners': list},
        'place': {'piece': str, 'on': str, 'at': list, 'turn': (int, float), 'comes_off': list, 'bolted': bool, 'also': str, 'also_at': list},
        'machine': {'id': str, 'title': str, 'uses': (int, float), 'makes': (int, float), 'pay': (int, float), 'cable': list, 'line': str, 'sound': str, 'loud': (int, float), 'waits': bool}}
OURS = 'wrench done unbolt hook rope horn beep chime diesel steam crusher screen belt mill shop winder pump blades water pour hum flame corona'.split()
bad, note = [], []
def nums(v, n): return isinstance(v, list) and len(v) == n and all(isinstance(q, (int, float)) and not isinstance(q, bool) and abs(q) <= 200 for q in v)
def load(p):
    try:
        with open(p, 'rb') as f: return tomllib.load(f)
    except FileNotFoundError: bad.append(f'{os.path.basename(p)} is missing')
    except (tomllib.TOMLDecodeError, UnicodeDecodeError) as e: bad.append(f'{os.path.basename(p)}: {e}')
    return {}
def wav(p, what):
    try:
        with open(p, 'rb') as f: b = f.read()
    except OSError: return bad.append(f'{what}: there is no {os.path.relpath(p, root)}')
    if b[:4] != b'RIFF' or b[8:12] != b'WAVE': return bad.append(f'{what}: not a .wav file')
    i = b.find(b'fmt ')
    if i < 0: return bad.append(f'{what}: not a .wav file')
    kind, ch, rate, _, _, bits = struct.unpack_from('<HHIIHH', b, i + 8)
    if kind not in (1, 0xFFFE) or bits != 16 or ch > 2: bad.append(f'{what}: it has to be 16 bit PCM with one or two channels, not {bits} bit')
    if len(b) > 24 << 20: bad.append(f'{what}: over 24 MB')
def main():
    here = os.path.dirname(os.path.abspath(__file__)); kit = {r['id'] for r in csv.DictReader(open(os.path.join(here, 'kit_pieces.csv'), encoding='utf-8'))}
    A, C = load(os.path.join(root, 'steel_addon.toml')), load(os.path.join(root, 'construction.toml')); sold = {o.get('id'): o for o in C.get('object', [])}
    if not A: return
    if A.get('kit') != 1: bad.append('kit = 1 is missing at the top of steel_addon.toml')
    for k in A:
        if k not in ('kit', 'name', 'piece', 'place', 'machine'): bad.append(f'"{k}" is not known')
    for t, keys in KEYS.items():
        for n, q in enumerate(A.get(t, []), 1):
            who = f'[[{t}]] {n} ({q.get("id") or q.get("piece") or "?"})'
            for k, v in q.items():
                if k not in keys: bad.append(f'{who}: "{k}" is not known')
                elif not isinstance(v, keys[k]) or (isinstance(v, bool) and keys[k] is not bool): bad.append(f'{who}: {k} is of the wrong kind')
            for k in ({'piece': ['id'], 'place': ['piece', 'on', 'at'], 'machine': ['id']}[t]):
                if k not in q: bad.append(f'{who}: needs {k}')
            for k in ('id', 'piece', 'on', 'also'):
                if isinstance(q.get(k), str) and not re.fullmatch(r'[a-z0-9_]{3,39}', q[k]): bad.append(f'{who}: {k} = "{q[k]}" is not an id (3 to 39 small letters, digits, _)')
    P = {p.get('id'): p for p in A.get('piece', [])}
    for i, p in P.items():
        who = f'piece {i}'
        if str(i).startswith('stl_'): bad.append(f'{who}: ids that begin with stl_ are the kit\'s')
        if i not in sold: bad.append(f'{who}: not in construction.toml')
        elif not (sold[i].get('movable') and sold[i].get('fixed_once_settled')): bad.append(f'{who}: construction.toml needs movable = true and fixed_once_settled = true, or a crane cannot bring it')
        E = p.get('ends', []); B = p.get('box')
        if len(E) > 4: bad.append(f'{who}: 4 ends at most')
        for e in E:
            if not nums(e, 3): bad.append(f'{who}: each end is [x, y, z]')
        if B is None: note.append(f'{who}: no box, so it is hard to pick by looking at it'); continue
        B = [B] if len(B) == 2 and B[0] and isinstance(B[0][0], (int, float)) else B
        if not all(isinstance(b, list) and len(b) == 2 and nums(b[0], 3) and nums(b[1], 3) for b in B): bad.append(f'{who}: box is [[low x, y, z], [high x, y, z]], or a list of those'); continue
        lo = [min(min(b[0][k], b[1][k]) for b in B) for k in range(3)]; hi = [max(max(b[0][k], b[1][k]) for b in B) for k in range(3)]
        for e in E:
            if nums(e, 3) and any(e[k] < lo[k] - .5 or e[k] > hi[k] + .5 for k in range(3)): note.append(f'{who}: the end {e} lies outside its box')
        if not p.get('kg'): note.append(f'{who}: no kg, so no tag line')
        if not any(q.get('piece') == i for q in A.get('place', [])): note.append(f'{who}: no [[place]], so it can be bolted nowhere')
    for q in A.get('place', []):
        who = f'{q.get("piece")} on {q.get("on")}'
        for k in ('piece', 'on', 'also'):
            i = q.get(k)
            if i and i.startswith('stl_') and i not in kit: bad.append(f'{who}: the kit has no {i}')
            elif i and not i.startswith('stl_') and i not in sold: note.append(f'{who}: {i} is not in your construction.toml. Fine if another mod sells it')
        if q.get('piece') and not q['piece'].startswith('stl_') and q['piece'] not in P: bad.append(f'{who}: {q["piece"]} has no [[piece]]')
        for k in ('at', 'comes_off', 'also_at'):
            if k in q and not nums(q[k], 3): bad.append(f'{who}: {k} is [x, y, z]')
        if ('also' in q) != ('also_at' in q): bad.append(f'{who}: also and also_at go together')
    for m in A.get('machine', []):
        who = f'machine {m.get("id")}'
        if ((m.get('uses') or 0) > 0) == ((m.get('makes') or 0) > 0): bad.append(f'{who}: either uses or makes')
        if m.get('line', 'low') not in ('low', 'medium', 'high'): bad.append(f'{who}: line is "low", "medium" or "high"')
        if 'cable' not in m: note.append(f'{who}: no cable, so its cable ends 3 m over its origin')
        s = m.get('sound')
        if s and s.startswith('./'): wav(os.path.join(root, 'sounds', *s[2:].split('/')) + '.wav', f'{who}, sound {s}')
        elif s and '/' not in s and s not in OURS: bad.append(f'{who}: the kit has no sound "{s}". For a file of yours write "./{s}"')
    for i, o in sold.items():
        f = os.path.join(root, *str(o.get('mesh', '')).split('/'))
        for g in (f, os.path.splitext(f)[0] + '.toml'):
            if not os.path.isfile(g): bad.append(f'{i}: there is no {os.path.relpath(g, root)}')
    off = os.path.join(root, 'official')
    for d in os.listdir(off) if os.path.isdir(off) else []:
        n = len(load(os.path.join(off, d, 'mod.toml')).get('item', []))
        if n > 32: bad.append(f'official/{d}: {n} items, the game takes 32 in a folder')
    print(f'{A.get("name", root)}: {len(P)} pieces, {len(A.get("place", []))} places, {len(A.get("machine", []))} machines')
if len(sys.argv) != 2 or not os.path.isdir(sys.argv[1]): sys.exit(__doc__)
root = os.path.abspath(sys.argv[1]); main()
for b in bad: print('  WRONG  ' + b)
for n in note: print('  note   ' + n)
print('Nothing wrong found' if not bad else f'{len(bad)} to put right'); sys.exit(bool(bad))
