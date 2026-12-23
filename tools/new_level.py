#!/usr/bin/env python3
"""Start work on a course: fetch it, check it, and make its folder, title mod and record.

Usage (repo root): python3 -I tools/new_level.py ABC-DEF-GHI      (dashes and case do not matter)
Safe to run again: whatever exists is kept. A course can be opened only with the player's own game files in place
(tools/smm2_course_crypt.py): without them it is fetched and the rest waits for the next run. Writes
  levels/<ID>/course/            course_data.bcd (as served), course_data.decrypted.bin, level_info.json (without what the
                                 server says about the players: only the maker's name and code are kept)
  levels/<ID>/README.md          the level's record, with a Status block a later session can pick up from
  extracted/levels/<ID>/title_mod   the course as the title-screen course (only once the game files are set up)
The course comes from tgrcode.com, or from the Wizulus mirror when that fails; the course file's own checksums (CMAC
and CRC32) decide whether it is good. If the course ID is already in levels/, it prints the Status block of its README and changes nothing. At the end it prints what
the community's list of locks says about the course (beaten or not, guessed difficulty, known shortcuts), when it can.
"""
import csv, functools, io, json, os, re, struct, subprocess, sys, urllib.request
print = functools.partial(print, flush=True)   # (keeps its lines in order with those of the tools it runs)
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOSTS = ['https://tgrcode.com/mm2', 'https://smm2.wizul.us/mm2']
LIST = 'https://docs.google.com/spreadsheets/d/1peK2K2YJ1YSbbvYt7aexBwQ4UKxNHwhxrGbXvjmWlt8'
ROMFS = f'{P}/reference/smm2recomp/recomp/private/smm2/extracted/romfs'
README = '''# {id}: "{name}"

{style}, {theme}, time limit {time}. Description: "{desc}". At download: {clears} clears in
{attempts} attempts; the maker's own upload clear took {upload}. Clear condition: {cond}.

## Status

Keep this block current: it is what the next session (and the player) reads first.

- **Stage:** 1 analyze  (1 analyze, 2 simulate, 3 search, 4 prove in the game, 5 teach the player, done, stopped)
- **In one sentence for the player:** Just fetched; nothing is known about it yet.
- **Verdict:** not reached. (go / stop, with the odds and the expected search time behind it)
- **Running now:** nothing. (what, where, how to see it, how to stop it)
- **Next step:** run it idle and look at both areas.

## Route

## The machine

## Input, state, check

## Odds and plan

## Open questions

## Files
'''
def fetch(kind, cid):
    err = []
    for h in HOSTS:
        try:
            r = urllib.request.Request(f'{h}/{kind}/{cid}', headers={'User-Agent': 'curl/8'})
            d = urllib.request.urlopen(r, timeout=40).read()
            if kind == 'level_data' and len(d) != 0x5C000: raise ValueError(f'{len(d)} bytes, not a course: {d[:80]!r}')
            if kind == 'level_info' and 'name' not in json.loads(d): raise ValueError(d[:120].decode(errors='replace'))
            return d, h
        except Exception as e: err.append(f'  {h}: {e}')
    sys.exit(f'new_level: could not fetch {kind} for {cid}\n' + '\n'.join(err) + '\nCheck the ID with the player (9 characters; 0 and O, 1 and I are easy to confuse).')
def trimmed(d):
    """The listing without the players' accounts, faces and records, which nothing here needs."""
    i = json.loads(d)
    for k in ('first_completer', 'record_holder', 'comments'): i.pop(k, None)
    for k in [k for k in i if k.startswith('unk')]: del i[k]
    if isinstance(i.get('uploader'), dict): i['uploader'] = {k: i['uploader'].get(k) for k in ('name', 'code')}
    return json.dumps(i, ensure_ascii=False, indent=1).encode()
def listed(ID):
    """The line about this course in the community's list of chaos locks (kept by players; its columns are theirs)."""
    try:
        with urllib.request.urlopen(f'{LIST}/export?format=csv', timeout=20) as f: rows = list(csv.DictReader(io.StringIO(f.read().decode())))
        hit = [x for x in rows if (x.get('ID') or '').strip().upper() == ID]
    except Exception as e: return f"the community's list of locks could not be read ({e}): {LIST}"
    if not hit: return f"not in the community's list of locks ({len(rows)} courses): {LIST}"
    say = lambda k: (hit[0].get(k) or '').strip()
    return (f"in the community's list of locks: {say('Type')}, beaten: {'yes' if say('Beaten') == 'cleared' else say('Beaten').strip('-') or 'no'}, "
            f"guessed difficulty: {say('Estimated Difficulty') or 'none'}" + (f", comment: \"{say('Comments')}\"" if say('Comments') else ''))
def main():
    if len(sys.argv) != 2: sys.exit(__doc__)
    cid = re.sub(r'[^0-9A-Z]', '', sys.argv[1].upper())
    if len(cid) != 9: sys.exit(f'new_level: a course ID has 9 letters and digits (ABC-DEF-GHI); got {len(cid)}')
    ID = '-'.join((cid[:3], cid[3:6], cid[6:])); L = f'{P}/levels/{ID}'; C = f'{L}/course'
    if os.path.exists(f'{L}/README.md'):
        print(f'{ID} has been worked on before: read levels/{ID}/README.md'
              + (f'\nTHERE IS A GUIDE FOR THE PLAYER: levels/{ID}/HAND_GUIDE.md' if os.path.exists(f'{L}/HAND_GUIDE.md') else ''))
        m = re.search(r'^## Status\n(.*?)^## ', open(f'{L}/README.md').read(), re.M | re.S)
        print('\n'.join(l for l in m[1].splitlines() if l[:1] in '- ' and l) if m else '(its README has no Status block yet: add one)')
    for kind, name in (('level_info', 'level_info.json'), ('level_data', 'course_data.bcd')):
        if not os.path.exists(f'{C}/{name}'):
            d, h = fetch(kind, cid); os.makedirs(C, exist_ok=True); open(f'{C}/{name}', 'wb').write(trimmed(d) if kind == 'level_info' else d); print(f'fetched {name} from {h}')
    if not os.path.exists(f'{C}/course_data.decrypted.bin'):
        py = f'{P}/.venv/bin/python' if os.path.exists(f'{P}/.venv/bin/python') else sys.executable
        r = subprocess.run([py, '-I', f'{P}/tools/smm2_course_crypt.py', 'decrypt', f'{C}/course_data.bcd', f'{C}/course_data.decrypted.bin'])
        if r.returncode: print('new_level: the course is fetched but not opened yet (see the line above; "No module named cryptography": bash tools/setup_lab.sh python)')
    i = json.load(open(f'{C}/level_info.json'))
    cond = f"{i['clear_condition_name']} n = {i['clear_condition_magnitude']}" if i.get('clear_condition') else 'none'
    print(f"{ID}: \"{i['name']}\", {i['game_style_name']}, {i['theme_name']}; {i['clears']} clears in {i['attempts']} attempts when downloaded; condition: {cond}")
    print(f"maker's description: \"{i['description']}\"; the maker's own clear took {i['upload_time_pretty']}")
    if not os.path.exists(f'{L}/README.md'):
        open(f'{L}/README.md', 'w').write(README.format(id=ID, name=i['name'], style=i['game_style_name'], theme=i['theme_name'],
            desc=i['description'], clears=i['clears'], attempts=i['attempts'], upload=i['upload_time_pretty'], cond=cond,
            time=struct.unpack_from('<h', open(f'{C}/course_data.decrypted.bin', 'rb').read(), 4)[0] if os.path.exists(f'{C}/course_data.decrypted.bin') else '(not read yet)'))
        print(f'started levels/{ID}/README.md')
    if os.path.exists(f'{C}/course_data.decrypted.bin') and '(not read yet)' in open(f'{L}/README.md').read():   # (fetched before the game files were there)
        t = open(f'{L}/README.md').read(); open(f'{L}/README.md', 'w').write(t.replace('(not read yet)', str(struct.unpack_from('<h', open(f'{C}/course_data.decrypted.bin', 'rb').read(), 4)[0]), 1))
    mod = f'{P}/extracted/levels/{ID}/title_mod'
    if os.path.isdir(f'{mod}/romfs/Course') or (ID == 'N7Q-04Y-GSF' and os.path.isdir(f'{P}/extracted/title_mod')): print('title mod: there')
    elif os.path.isdir(f'{ROMFS}/Course'): subprocess.run([sys.executable, '-I', f'{P}/tools/make_title_mod.py', ROMFS, f'{C}/course_data.bcd', mod], check=True)
    else: print('title mod: not made (the game files are not set up yet: python3 -I tools/doctor.py). Only needed to run the course; run this again then.')
    print(listed(ID))
main()
