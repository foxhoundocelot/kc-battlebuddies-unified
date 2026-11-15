# KC Battle Buddies emoji set: 64 pixel emojis, 12x12, drawn as text art.
# The ORDER is part of the radio protocol (buddies send emoji as ESC + (0x20 + index)),
# so only ever ADD new emojis at the end.
# Run: python assets/emoji/emoji.py   -> emoji_sheet.png, emoji_preview.png,
#      src/core/emoji_table.h (names + UTF-8, shared by buddies and handhelds)
#      src/handheld/hh_emoji_data.h (pixels)
import os
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

PAL = {
    'k': (18, 18, 28), 'w': (245, 245, 250), 's': (180, 186, 196), 'S': (110, 116, 128),
    'r': (236, 64, 76), 'R': (150, 30, 48), 'o': (250, 146, 44), 'y': (255, 214, 64), 'Y': (196, 140, 24),
    'g': (96, 216, 96), 'G': (40, 140, 60), 'c': (90, 230, 255), 'b': (64, 132, 240), 'B': (34, 62, 150),
    'p': (190, 110, 250), 'P': (250, 120, 170), 'n': (160, 100, 56), 'N': (100, 60, 30), 't': (250, 206, 150),
    'l': (170, 220, 255), 'v': (120, 60, 200),
}

E = []   # (name, utf8, art)
def em(name, utf8, art):
    rows = [r for r in art.strip('\n').split('\n')]
    rows = [r.strip() for r in rows]
    assert len(rows) == 12 and all(len(r) == 12 for r in rows), (name, [len(r) for r in rows], len(rows))
    E.append((name, utf8, rows))

# ---------------- row 0: status ----------------
em('ok', '✅', '''
............
..gggggggg..
.gGGGGGGGGg.
.gGGGGGGwGg.
.gGGGGGwwGg.
.gGwGGwwGGg.
.gGwwwwGGGg.
.gGGwwGGGGg.
.gGGGGGGGGg.
.gGGGGGGGGg.
..gggggggg..
............''')
em('no', '❌', '''
............
.rr......rr.
.rRr....rRr.
..rRr..rRr..
...rRrrRr...
....rRRr....
....rRRr....
...rRrrRr...
..rRr..rRr..
.rRr....rRr.
.rr......rr.
............''')
em('warn', '⚠', '''
.....kk.....
....kyyk....
....kyyk....
...kyyyyk...
...kykkyk...
..kyykkyyk..
..kyykkyyk..
.kyyykkyyyk.
.kyyyyyyyyk.
kyyyykkyyyyk
kyyyyyyyyyyk
.kkkkkkkkkk.''')
em('alert', '🚨', '''
............
.y...rr...y.
..y.rrrr.y..
....rwrr....
...rwrrrr...
...rwrrrr...
...rrrrrr...
..rrrrrrrr..
..SSSSSSSS..
.SsssssssssS
.SSSSSSSSSS.
............''')
em('stop', '🛑', '''
...rrrrrr...
..rRRRRRRr..
.rRRRRRRRRr.
rRRRRRRRRRRr
rRRRRRRRRRRr
rRwwwwwwwwRr
rRwwwwwwwwRr
rRRRRRRRRRRr
rRRRRRRRRRRr
.rRRRRRRRRr.
..rRRRRRRr..
...rrrrrr...''')
em('sync', '🔄', '''
............
....cccc..c.
..cc....ccc.
.c.....cccc.
.c..........
c...........
...........c
..........c.
.cccc.....c.
.ccc....cc..
.c..cccc....
............''')
em('zzz', '💤', '''
......bbbbb.
.........b..
........b...
.......bbbbb
..bbbb......
....b.......
...b........
..bbbb......
.......lll..
........l...
.......lll..
............''')
em('question', '❓', '''
....rrrr....
...rRRRRr...
..rRr..rRr..
..rr...rRr..
......rRr...
.....rRr....
.....rRr....
.....rr.....
............
.....rr.....
.....rr.....
............''')
# ---------------- row 1: battle ----------------
em('swords', '⚔', '''
k..........k
ks........sk
.ks......sk.
..ks....sk..
...ks..sk...
....kssk....
....skks....
...sk..ks...
.nnk....knn.
.Nn......nN.
Nn........nN
N..........N''')
em('shield', '🛡', '''
.kkkkkkkkkk.
kbbbbsbbbbbk
kbBbbsbbbBbk
kbbbbsbbbbbk
kssssssssssk
kbbbbsbbbbbk
kbBbbsbbbBbk
.kbbbsbbbbk.
.kbbbsbbbbk.
..kbbsbbbk..
...kbsbbk...
....kkkk....''')
em('boom', '💥', '''
.....y......
..y..yy..y..
...yyoyy.y..
..yyoroyyy..
yyyoorrooyy.
.yoorwwroy..
.yorwwwwroyy
yyoorwwrooy.
..yyoorroyy.
..y.yyoyy...
.y...yy..y..
.....y......''')
em('fire', '🔥', '''
.....r......
....rr......
....rorr....
...roorr.r..
..rooorr.rr.
..rooyoorrr.
.rroyyyoorr.
.roywwyyorr.
.royywwyoor.
.rooyyyyoor.
..rrooooor..
...rrrrrr...''')
em('bolt', '⚡', '''
......kkkk..
.....kyyyk..
....kyyyk...
...kyyyk....
..kyyyykkk..
.kyyyyyyyk..
..kkkkyyk...
....kyyk....
...kyyk.....
..kyyk......
..kyk.......
..kk........''')
em('target', '🎯', '''
...rrrrrr...
..rwwwwwwr..
.rwrrrrrrwr.
rwrwwwwwwrwr
rwrwrrrrwrwr
rwrwrkkrwrwr
rwrwrkkrwrwr
rwrwrrrrwrwr
rwrwwwwwwrwr
.rwrrrrrrwr.
..rwwwwwwr..
...rrrrrr...''')
em('skull', '💀', '''
...kkkkkk...
..kwwwwwwk..
.kwwwwwwwwk.
.kwwwwwwwwk.
.kwkkwwkkwk.
.kwkkwwkkwk.
.kwwwkkwwwk.
..kwwwwwwk..
...kwwwwk...
...kwkwkwk..
....kkkkk...
............''')
em('trophy', '🏆', '''
.kkkkkkkkkk.
kyykyyyykyyk
ky.kywyykyk.
.kykywyykyk.
..kkyyyykk..
....kyyk....
.....yy.....
.....YY.....
....kyyk....
...kkkkkk...
...kYYYYk...
...kkkkkk...''')
# ---------------- row 2: feelings ----------------
em('heart', '💖', '''
............
.kkk....kkk.
kPPPk..kPPPk
kPwPPkkPPPPk
kPwPPPPPPPPk
kPPPPPPPPPPk
.kPPPPPPPPk.
..kPPPPPPk..
...kPPPPk...
....kPPk....
.....kk.....
............''')
em('broken', '💔', '''
............
.kkk...kkk..
krrrk.krrrk.
krwrrk.rrrrk
krwrrk.krrrk
krrrrrk.krrk
.krrrk.krrk.
..krrrk.kk..
...krrk.k...
....krk.....
.....k......
............''')
em('smirk', '😏', '''
...kkkkkk...
..kyyyyyyk..
.kyyyyyyyyk.
kyykkyyyyyyk
kyyyyyykkyyk
kyykyyyykyyk
kyyyyyyyyyyk
kyyyyyyykyyk
kyykkkkkyyyk
.kyyyyyyyyk.
..kyyyyyyk..
...kkkkkk...''')
em('grin', '😀', '''
...kkkkkk...
..kyyyyyyk..
.kyyyyyyyyk.
kyyykyykyyyk
kyyykyykyyyk
kyyyyyyyyyyk
kykkkkkkkkyk
kykwwwwwwkyk
kyykwwwwkyyk
.kyykkkkyyk.
..kyyyyyyk..
...kkkkkk...''')
em('cry', '😢', '''
...kkkkkk...
..kyyyyyyk..
.kyyyyyyyyk.
kyykkyykkyyk
kyyyyyyyyyyk
kyykyyyyyyyk
kylkyyyyyyyk
kylyykkkyyyk
kllyk...kyyk
.kyyyyyyyyk.
..kyyyyyyk..
...kkkkkk...''')
em('angry', '😡', '''
...kkkkkk...
..korrrrok..
.kroooooork.
krkkooookkrk
krookookoork
krokkookkork
kroooooooork
krookkkkoork
krokrrrrkork
.krooooooork
..krrrrrrk..
...kkkkkk...''')
em('dizzy', '😵', '''
...kkkkkk...
..kyyyyyyk..
.kyyyyyyyyk.
kykykyykykyk
kyykyyyykyyk
kykykyykykyk
kyyyyyyyyyyk
kyyyykkyyyyk
kyyykyykyyyk
.kyyykkyyyk.
..kyyyyyyk..
...kkkkkk...''')
em('handshake', '🤝', '''
............
............
kk..tttt..kk
bkttnttnttkb
bktttttttttb
bkttkttktttb
bkkttkttkttb
bk.kttkttkkb
bk..kttkk.kb
kk...kk...kk
............
............''')
# ---------------- row 3: tech ----------------
em('radar', '📡', '''
.......c....
.....c..c...
...c..c..c..
.ssss..c.c..
sswwss..c...
sswwwSs.....
.sswwwSs....
..ssSSSs....
...ssSSs....
.....kS.....
....kSSk....
...kkkkkk...''')
em('battery', '🔋', '''
............
............
.kkkkkkkkkk.
.kggggggg.kk
.kgGgGgGg.kk
.kgGgGgGg.kk
.kgGgGgGg.kk
.kggggggg.kk
.kkkkkkkkkk.
............
............
............''')
em('plug', '🔌', '''
...s...s....
...s...s....
..kkkkkkk...
..kSSSSSk...
..kSSSSSk...
..kSSSSSk...
...kSSSk....
....kSk.....
.....k......
.....k......
......k.....
.......kkkk.''')
em('floppy', '💾', '''
kkkkkkkkkkk.
kBkssssskBkk
kBkssssskBBk
kBkssskskBBk
kBkssssskBBk
kBBkkkkkBBBk
kBBBBBBBBBBk
kBwwwwwwwwBk
kBwkkkkkkwBk
kBwwwwwwwwBk
kBwkkkkkkwBk
kkkkkkkkkkkk''')
em('computer', '💻', '''
............
..kkkkkkkk..
..kbbbbbbk..
..kbcbbbbk..
..kbbcbbbk..
..kbcbbbbk..
..kbbbbbbk..
..kkkkkkkk..
.ksssssssssk
ksSsSsSsSsSk
kkkkkkkkkkkk
............''')
em('robot', '🤖', '''
.....r......
.....k......
..kkkkkkkk..
.kssssssssk.
.kskkssskkk.
kkskcksskcks
.kskkssskks.
.kssssssssk.
.kskkkkkkskk
.ksssssssskk
..kkkkkkkk..
............''')
em('gear', '⚙', '''
.....kk.....
..kk.ss.kk..
..kssssssk..
...ssSSss...
.kssSkkSssk.
kssSk..kSssk
kssSk..kSssk
.kssSkkSssk.
...ssSSss...
..kssssssk..
..kk.ss.kk..
.....kk.....''')
em('tools', '🛠', '''
.ss......ss.
sSs.....sSs.
.sss...sss..
..sss.sss...
...sssss....
....sss.....
...ssnss....
..ssnNnss...
.ss.nNn.ss..
ss..nNn..ss.
s...nNn...s.
....nnn.....''')
# ---------------- row 4: games + music ----------------
em('gamepad', '🎮', '''
............
............
..kkkkkkkk..
.kssssssssk.
kssksssrsssk
skkksssssbsk
kssksssgsssk
ksssssssssk.
ksskkkkkkssk
.kk......kk.
............
............''')
em('joystick', '🕹', '''
....rrr.....
...rrwrr....
...rrrrr....
....rrr.....
.....S......
.....S......
.....S......
..kkkSkkk...
.kSSSSSSSk..
kSSySSSSSSk.
kkkkkkkkkkk.
............''')
em('invader', '👾', '''
............
..g......g..
...g....g...
..gggggggg..
.ggkggggkgg.
gggggggggggg
g.gggggggg.g
g.g......g.g
...gg..gg...
............
............
............''')
em('dice', '🎲', '''
..kkkkkkkk..
.kwwwwwwwwk.
kwkkwwwwkkwk
kwkkwwwwkkwk
kwwwwwwwwwwk
kwwwwkkwwwwk
kwwwwkkwwwwk
kwwwwwwwwwwk
kwkkwwwwkkwk
kwkkwwwwkkwk
.kwwwwwwwwk.
..kkkkkkkk..''')
em('note', '🎵', '''
.....pppppp.
.....p....p.
.....pppppp.
.....p....p.
.....p....p.
.....p....p.
.....p....p.
..ppp...pppp
.ppppp.ppppp
.ppppp.ppppp
..ppp...ppp.
............''')
em('speaker', '🔊', '''
.....kk.....
....kSk...c.
...kSSk.c..c
kkkSSSk..c.c
kssSSSk.c.c.
kssSSSk.c.c.
kssSSSk.c.c.
kkkSSSk..c.c
...kSSk.c..c
....kSk...c.
.....kk.....
............''')
em('cassette', '📼', '''
............
kkkkkkkkkkkk
kSSSSSSSSSSk
kSpppppppppk
kSkkkkkkkkSk
kSkwkSSkwkSk
kSkkkSSkkkSk
kSSSSSSSSSSk
kSSkkkkkkSSk
kkkkkkkkkkkk
............
............''')
em('party', '🎉', '''
.......y..p.
..c..p...y..
.......P....
....yrry..c.
...yrrryy...
...ooryy.p..
..yoory.....
..yooyy..c..
.yoyy.......
.oyy..y.....
kyy.........
k...........''')
# ---------------- row 5: elements + weather ----------------
em('water', '💧', '''
.....k......
.....b......
....kbk.....
....bbb.....
...kbbbk....
...bbbbb....
..kbwbbbk...
..bwbbbbb...
..bwbbbbb...
..kbbbbbk...
...kbbbk....
....kkk.....''')
em('ice', '❄', '''
.....l......
...l.l.l....
....lll.....
.l...l...l..
..l..l..l...
lllllwlllll.
..l..l..l...
.l...l...l..
....lll.....
...l.l.l....
.....l......
............''')
em('leaf', '🌿', '''
.........gg.
.......ggGg.
......gGGgg.
....ggGGgg..
...gGGgGg...
..gGGgGgg...
..ggGgGg....
..gGggg.....
...ggg......
..G.........
.G..........
G...........''')
em('bug', '🐛', '''
............
............
..........kk
.........kgk
..kk.kk.kggk
.kggkggkgkgk
kgGgGgGgGggk
kgggggggggk.
.kkkkkkkkk..
.k..k..k....
............
............''')
em('star', '🌟', '''
.....yy.....
.....yy.....
....yyyy....
yyyyywwyyyyy
.yyyywwyyyy.
..yyyyyyyy..
...yyyyyy...
...yyyyyy...
..yyyyyyyy..
..yyy..yyy..
.yy......yy.
............''')
em('sparkles', '✨', '''
....y.......
....y.......
..yywyy.....
....y.....c.
....y....ccc
..........c.
.......y....
......yyy...
....yyywyyy.
......yyy...
.......y....
............''')
em('thermo', '🌡', '''
.....kk.....
....kwwk....
....kwrk....
....kwrk....
....kwrk....
....kwrk....
....kwrk....
...kwrrrk...
..kwrrrrrk..
..kwrrrrrk..
...krrrrk...
....kkkk....''')
em('rain', '🌧', '''
............
....sss.....
..sswwwss...
.swwwwwwws..
swwwwwwwwws.
sSSSSSSSSSS.
............
.b..b..b..b.
b..b..b..b..
.....b..b...
..b.........
............''')
# ---------------- row 6: items + odds ----------------
em('coin', '🪙', '''
...kkkkkk...
..kyyyyyyk..
.kyYYYYYYyk.
kyYyyyyyyYyk
kyYyyYYyyYyk
kyYyYyyyyYyk
kyYyYyyyyYyk
kyYyyYYyyYyk
kyYyyyyyyYyk
.kyYYYYYYyk.
..kyyyyyyk..
...kkkkkk...''')
em('gem', '💎', '''
............
..kkkkkkkk..
.kclcllclck.
kcllclclllck
kkkkkkkkkkkk
.kcbllcbblk.
..kcbllbbk..
...kcblbk...
....kcbk....
.....kk.....
............
............''')
em('crown', '👑', '''
............
............
y....y....y.
yy..yyy..yy.
yyy.yyy.yyy.
yyyyyryyyyy.
yyyyyyyyyyy.
yryyybyyyry.
yyyyyyyyyyy.
YYYYYYYYYYY.
............
............''')
em('flask', '🧪', '''
....kkkk....
....kssk....
....kssk....
....kssk....
...kssssk...
...kgggsk...
..kggwggsk..
..kgggggsk..
.kggggwgggk.
.kgggggggggk
.kgggggggggk
..kkkkkkkkk.''')
em('rocket', '🚀', '''
.........kkk
........kwwk
.......kwbwk
......kwwwk.
..kk.kwwwk..
.kook.kwk...
..koowwwk...
...kowwk....
..kroook....
.kro.kk.....
.ro.........
r...........''')
em('ghost', '👻', '''
...kkkkk....
..kwwwwwk...
.kwwwwwwwk..
.kwkkwkkwk..
.kwkkwkkwk..
.kwwwwwwwk..
.kwwwkwwwk..
.kwwwwwwwk..
.kwwwwwwwk..
.kwkwkwkwk..
.kk.k.k.kk..
............''')
em('eye', '👁', '''
............
............
...kkkkkk...
..kwwwwwwk..
.kwwwbbwwwk.
kwwwbkkbwwwk
kwwwbkkbwwwk
.kwwwbbwwwk.
..kwwwwwwk..
...kkkkkk...
............
............''')
em('search', '🔍', '''
..kkkkk.....
.kllllk.....
kllwllllk...
klwllllllk..
kllllllllk..
kllllllllk..
.klllllllk..
..kkkkkkSk..
........kSk.
.........kSk
..........kS
...........k''')
# ---------------- row 7: misc ----------------
em('gift', '🎁', '''
...r....r...
....r..r....
.....rr.....
.kkkkrrkkkk.
.kppprrpppk.
.kkkkrrkkkk.
..kpprrppk..
..kpprrppk..
..kpprrppk..
..kpprrppk..
..kkkkkkkk..
............''')
em('chart', '📈', '''
kkkkkkkkkkkk
kwwwwwwwwwwk
kwwwwwwwwgwk
kwwwwwwwggwk
kwwwwwwgwwwk
kwwgwwgwwwwk
kwggwgwwwwwk
kwgwggwwwwwk
kgwwgwwwwwwk
kwwwwwwwwwwk
kwwwwwwwwwwk
kkkkkkkkkkkk''')
em('brain', '🧠', '''
............
...PPPPPP...
..PPpPPpPP..
.PPpPPPpPPP.
.PpPPpPPPpP.
.PPPpPPpPPP.
.PpPPPpPPpP.
.PPPpPPPpPP.
..PPPPpPPP..
...PPP.PP...
............
............''')
em('muscle', '💪', '''
............
.....tt.....
....tttt....
....t.tt....
.......tt...
..ttt...tt..
.tttttt.tt..
ttttttttttt.
tttttttttt..
.tttttttt...
............
............''')
em('shades', '🕶', '''
............
............
............
SSSSSSSSSSSS
SvvvvSSvvvvS
SvwvvS.vwvvS
SvvvvS.vvvvS
.SvvS...SvvS
..SS.....SS.
............
............
............''')
em('pingpong', '🏓', '''
............
..rrrr......
.rrrrrr.....
rrrrrrrr....
rrrrrrrr....
rrrrrrrr..w.
.rrrrrr..www
..rrrrn...w.
......nn....
.......nn...
........nn..
.........n..''')
em('clock', '⏰', '''
.r........r.
rr.kkkkkk.rr
..kwwwwwwk..
.kwwwkwwwwk.
.kwwwkwwwwk.
.kwwwkwwwwk.
.kwwwkkkwwk.
.kwwwwwwwwk.
.kwwwwwwwwk.
..kwwwwwwk..
...kkkkkk...
..k......k..''')
em('megaphone', '📢', '''
............
.........kk.
.......kkok.
.....kkoook.
.kkkkooooook
.kwwooooooko
.kwwooooook.
.kkkkooooook
...kkkkoook.
...k...kkok.
...k.....kk.
...k........''')

assert len(E) == 64, len(E)
N = len(E)

# ---- sheet + preview ----
sheet = Image.new('RGBA', (12 * 8, 12 * 8), (0, 0, 0, 0))
for i, (name, u, rows) in enumerate(E):
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch != '.': sheet.putpixel(((i % 8) * 12 + x, (i // 8) * 12 + y), PAL[ch] + (255,))
sheet.save(os.path.join(HERE, 'emoji_sheet.png'))
prev = Image.new('RGB', (sheet.width, sheet.height), (16, 18, 28)); prev.paste(sheet, (0, 0), sheet)
prev.resize((prev.width * 6, prev.height * 6), Image.NEAREST).save(os.path.join(HERE, 'emoji_preview.png'))

# ---- shared table (names + UTF-8) ----
def cstr(s): return ''.join('\\x%02X' % b for b in s.encode('utf-8'))
t = ['// AUTO-GENERATED by assets/emoji/emoji.py - do not edit (add emojis there, at the END).',
     '// KC emoji set: 64 pixel emojis. Over the radio an emoji is ESC (0x1B) + (0x20 + index).',
     '#pragma once', '', '#define KC_EMOJI_COUNT %d' % N, '#define KC_EMOJI_ESC   0x1B', '',
     'struct KCEmoji { const char* name; const char* utf8; };',
     'static const KCEmoji KC_EMOJI[KC_EMOJI_COUNT] = {']
for i, (name, u, _) in enumerate(E):
    t.append('    { "%s", "%s" },   // %2d %s' % (name, cstr(u), i, u))
t += ['};', '']
open(os.path.join(ROOT, 'src', 'core', 'emoji_table.h'), 'w', encoding='utf-8').write('\n'.join(t) + '\n')

# ---- pixel data for the handheld (RGB565, byte-swapped for LovyanGFX buffers, 0 = transparent) ----
def sw565(c):
    r, g, b = c; v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    v = v or 0x0001
    return ((v & 0xFF) << 8) | (v >> 8)
keys = list(PAL.keys())
d = ['// AUTO-GENERATED by assets/emoji/emoji.py - do not edit.', '#pragma once', '',
     'static const uint16_t KC_EMOJI_PAL[%d] = { 0, %s };' % (len(keys) + 1, ', '.join('0x%04X' % sw565(PAL[k]) for k in keys)),
     'static const uint8_t KC_EMOJI_PIX[%d][144] PROGMEM = {' % N]
for i, (name, u, rows) in enumerate(E):
    vals = [0 if ch == '.' else keys.index(ch) + 1 for r in rows for ch in r]
    d.append('    { ' + ','.join(map(str, vals)) + ' },   // %s' % name)
d += ['};', '']
open(os.path.join(ROOT, 'src', 'handheld', 'hh_emoji_data.h'), 'w').write('\n'.join(d) + '\n')
print('ok', N)
