#!/usr/bin/env python3
"""Turns the Mini-Melbourne world into the data the Melbourne map is built from.

    python3 -I tools/melbourne/world.py   WORLD.mcworld WORKDIR    decode the blocks (once)
    python3 -I tools/melbourne/convert.py WORKDIR src/city/00_melbourne_data.inc

The world is one block to the metre. What comes out, on a grid of one metre:
  ground   height of the land, smoothed, and what covers it (road, footway, grass, water ...)
  deck     height of the bridge above the river
  columns  what stands on the ground, as runs of one material up each column, in half metres.
           Rooms are filled in: only what can be seen from the open air is kept apart.
  trees    where they stand, how tall and how wide; they are drawn as the game's own trees
  backdrop boxes beyond the edge of the model, so that streets do not end in nothing
Needs numpy and scipy, Pillow for the preview pictures.
"""
import base64, heapq, json, lzma, sys, zlib
import numpy as np
from scipy import ndimage as ndi

W, OUT = sys.argv[1], sys.argv[2]
V = np.load(W + '/mm.npy', mmap_mode='r')
NAMES = json.load(open(W + '/mm.json'))['names']
PAD = 104                      # metres of made-up surroundings
X0, X1, Z0, Z1 = 0, 880, 150, 1568   # the part of the world that is the city
YB, YT = 20, 238               # below the barrier ceiling
CX, CZ, SEA = 567, 628, 33.2   # Swanston and Collins Streets cross at the origin; the river lies at -2.2 m
V = np.asarray(V[X0:X1, Z0:Z1, YB:YT])
NX, NZ, NY = V.shape

# ---- what each block is ----
AIR, WATER, LEAF, LOG, THIN, SOLID = range(6)
PAL = {}
def mat(name): return PAL.setdefault(name, len(PAL))
for n in ('core shop dark blue teal grey bronze green white cream silver stone slate black brick clay brown tan wood yellow navy olive sky cyan orange red pink metal lamp hedge '
          'bluestone sand').split(): mat(n)
DYE = dict(white='white', silver='silver', gray='slate', black='black', cyan='cyan', light_blue='sky', blue='navy', green='olive', lime='olive', yellow='yellow', orange='orange', red='red',
           brown='brown', magenta='pink', pink='pink', purple='pink')
CLAY = dict(white='cream', silver='tan', gray='brown', black='dark', cyan='slate', light_blue='silver', blue='slate', green='olive', lime='olive', yellow='orange', orange='clay', red='brick',
            brown='brown', magenta='brick', pink='clay', purple='brick')
GLASS = dict(white='grey', silver='grey', gray='dark', black='dark', cyan='teal', light_blue='blue', blue='blue', green='green', lime='green', yellow='bronze', orange='bronze', red='bronze',
             brown='bronze', magenta='bronze', pink='bronze', purple='blue')
KEY = [('quartz', 'white'), ('snow', 'white'), ('bone', 'cream'), ('end_stone', 'cream'), ('end_brick', 'cream'), ('red_sandstone', 'clay'), ('sandstone', 'cream'), ('diorite', 'silver'),
       ('polished_andesite', 'stone'), ('andesite', 'stone'), ('granite', 'clay'), ('stonebrick', 'stone'), ('stone_brick', 'stone'), ('red_nether', 'brick'), ('nether', 'brown'), ('brick', 'brick'),
       ('hardened_clay', 'clay'), ('dark_oak', 'brown'), ('spruce', 'brown'), ('birch', 'tan'), ('oak', 'wood'), ('jungle', 'wood'), ('acacia', 'clay'), ('planks', 'wood'), ('wooden', 'wood'),
       ('iron', 'metal'), ('anvil', 'black'), ('coal', 'dark'), ('packed_ice', 'blue'), ('ice', 'blue'), ('prismarine', 'cyan'), ('diamond', 'cyan'), ('emerald', 'olive'), ('gold', 'yellow'),
       ('brown_mushroom', 'tan'), ('red_mushroom', 'red'), ('sponge', 'yellow'), ('clay', 'silver'), ('dirt', 'brown'), ('grass', 'hedge'), ('sand', 'sand'), ('obsidian', 'black'),
       ('silver_glazed', 'silver'), ('glazed', 'yellow'), ('cobble', 'stone'), ('noteblock', 'brown'), ('jukebox', 'brown'), ('gravel', 'stone'), ('smooth_stone', 'silver'), ('stone', 'stone')]
NOTHING = ('air', 'barrier', 'light_block', 'carpet', 'rail', 'button', 'wire', 'Wire', 'lever', 'web', 'plate', 'flower', 'tallgrass', 'double_plant', 'sapling', 'sign', 'torch', 'ladder', 'vine',
           'waterlily', 'banner', 'skull', 'reeds', 'deadbush', 'fire', 'kelp', 'seagrass', 'frame', 'daylight', 'repeater', 'comparator', 'snow_layer', 'coral', 'tripwire', 'chain', 'flower_pot')
kind = np.zeros(len(NAMES), np.uint8); mats = np.zeros(len(NAMES), np.uint8); half = np.zeros(len(NAMES), bool); step = np.zeros(len(NAMES), bool)
ground_cls = np.zeros(len(NAMES), np.uint8)
ROAD, WALK, PLAZA, GRASS, DIRT, WET, TRACK, STONE = range(1, 9)
for i, full in enumerate(NAMES):
    n = full.split(':')[-1]; b, _, st = n.partition('|'); dye = next((s[6:] for s in st.split(',') if s.startswith('color=')), None)
    if 'water' == b or b == 'flowing_water' or 'kelp' in b or 'seagrass' in b: kind[i] = WATER; continue
    if b == 'snow_layer' or any(s in b for s in NOTHING): continue
    if 'leaves' in b: kind[i] = LEAF; mats[i] = mat('hedge'); continue
    if b in ('log', 'log2', 'wood') or b.startswith('stripped'): kind[i] = LOG; mats[i] = mat('brown'); continue
    kind[i] = SOLID
    if 'glass' in b: mats[i] = mat(GLASS[dye] if dye else 'grey')
    elif any(s in b for s in ('fence', 'bars', '_wall', 'trapdoor', 'end_rod', 'cauldron', 'hopper')): kind[i] = THIN; mats[i] = mat('black' if 'iron' in b else 'stone' if 'wall' in b else 'brown')
    elif 'lamp' in b or 'glowstone' in b or 'antern' in b: mats[i] = mat('lamp')
    elif dye: mats[i] = mat((CLAY if 'clay' in b else DYE).get(dye, 'stone'))
    else: mats[i] = mat(next((v for k, v in KEY if k in n), 'stone'))
    if b == 'concrete' and dye == 'black' or b == 'wool' and dye == 'black': mats[i] = mat('dark')
    slab = 'slab' in b and 'double' not in b
    half[i] = slab and 'top_slot_bit=1' not in st; step[i] = 'stairs' in b
    ground_cls[i] = (ROAD if 'concretePowder' == b and dye in ('gray', 'black') else TRACK if 'concretePowder' == b or (b == 'wool' and dye in ('silver', 'white')) else GRASS if b in ('grass', 'moss_block') or
                     (b == 'concrete' and dye in ('green', 'lime')) or b.startswith('mycel') else DIRT if b in ('dirt', 'podzol', 'sand', 'gravel', 'farmland', 'grass_path', 'soul_sand') else
                     PLAZA if any(s in n for s in ('granite', 'brick', 'sandstone', 'hardened_clay', 'planks', 'wooden')) else WALK)
K = kind[V]; print('decoded', V.shape, [int((K == k).sum()) for k in range(6)])
inside = ((K == SOLID) | (K == WATER))[:, :, :45].any(2)
lab, n = ndi.label(inside); inside = lab == 1 + np.argmax(np.bincount(lab.ravel())[1:])
inside = ndi.binary_fill_holes(inside)

# ---- trees: masses of leaf and wood that are mostly leaf ----
plant = (K == LEAF) | (K == LOG)
lab, n = ndi.label(plant, np.ones((3, 3, 3)))
leafy = np.bincount(lab[K == LEAF], minlength=n + 1) / np.maximum(1, np.bincount(lab.ravel(), minlength=n + 1)); leafy[0] = 0
tree = leafy[lab] > .3
solid = (K == SOLID) | ((K == LOG) & ~tree)
top = solid & ~half[V]                                          # full height

# ---- the ground: from the roads outwards, by steps of a metre at most, wherever there is room to stand under the open sky ----
free = ~solid & (K != WATER)
stand = np.zeros_like(solid); stand[:, :, :-3] = solid[:, :, :-3] & free[:, :, 1:-2] & free[:, :, 2:-1]
surf = np.where(half[V], .5, 1.) + np.arange(NY)
hi = np.where(solid.any(2), NY - 1 - np.argmax(solid[:, :, ::-1], 2), 0)      # the highest block
C = ground_cls[V]
seed = np.zeros((NX, NZ), bool); g0 = np.zeros((NX, NZ))
road_y = np.where((C == ROAD) & stand & (np.arange(NY) < 40), np.arange(NY), -1).max(2)
seed = (road_y > 8) & (hi - road_y < 1)
near_road = ndi.distance_transform_edt(~seed, return_distances=False, return_indices=True)
street = ndi.gaussian_filter(road_y[tuple(near_road)].astype(float), 6) + 1
open_ = np.zeros((NX, NZ), bool)
cand = [[None] * 0]
ys = {}
G = np.full((NX, NZ), np.nan); Gb = np.zeros((NX, NZ), np.int16)
opensky = np.zeros((NX, NZ), bool)
idx = np.argwhere(stand & (np.arange(NY) < 46))
order = np.lexsort((idx[:, 2], idx[:, 1], idx[:, 0])); idx = idx[order]
start = np.searchsorted(idx[:, 0] * NZ + idx[:, 1], np.arange(NX * NZ + 1)); yy = idx[:, 2].tolist()
sf = surf[idx[:, 0], idx[:, 1], idx[:, 2]].tolist(); start = start.tolist()
sky = ndi.distance_transform_edt(~((hi < street + 7) & inside)) <= 5
heap = [(0., int(x), int(z), int(road_y[x, z]), float(surf[x, z, road_y[x, z]])) for x, z in np.argwhere(seed)]
heapq.heapify(heap); done = np.zeros((NX, NZ), bool); street_l = street.tolist(); sky_l = sky.tolist()
Gl = {}
while heap:
    c, x, z, y, h = heapq.heappop(heap)
    if done[x, z]: continue
    done[x, z] = True; G[x, z] = h; Gb[x, z] = y
    for a, b in ((x + 1, z), (x - 1, z), (x, z + 1), (x, z - 1)):
        if a < 0 or b < 0 or a >= NX or b >= NZ or done[a, b] or not sky_l[a][b]: continue
        k = a * NZ + b
        for q in range(start[k], start[k + 1]):
            if abs(sf[q] - h) <= 1.01 and -11 < sf[q] - street_l[a][b] < (6.5 if b > 725 and a > 470 else 2.6):
                heapq.heappush(heap, (c + .02 + abs(sf[q] - h), a, b, yy[q], sf[q])); break
print('ground reached', done.sum(), 'of', inside.sum())
ix, iz = np.indices((NX, NZ))
cls = np.where(done, C[ix, iz, Gb], 0).astype(np.uint8)
water_y = np.where((K == WATER).any(2), NY - 1 - np.argmax((K == WATER)[:, :, ::-1], 2), -1)
river = (water_y >= 0) & (water_y < 13)
lab, n = ndi.label(ndi.binary_closing(river, iterations=3)); river |= (lab == 1 + np.argmax(np.bincount(lab.ravel())[1:])) & (water_y >= 0) if n else river
pond = (water_y >= 13) & ~done & (hi <= water_y + 1)
# the bridge: ground with the river or the riverside walk under it
low = np.full((NX, NZ), np.nan)
zz = np.arange(NZ)[None, :] + Z0; xx = np.arange(NX)[:, None] + X0
span = done & (((xx > 548) & (xx < 592) & (zz > 1012) & (zz < 1114)) | ((xx > 505) & (xx < 603) & (zz > 1200) & (zz < 1285)))
air_under = np.zeros((NX, NZ), bool)
for x, z in np.argwhere(span):
    col = solid[x, z]; y = Gb[x, z] - 1
    while y > 4 and col[y]: y -= 1
    g = y
    while g > 4 and not col[g] and K[x, z, g] != WATER: g -= 1
    if Gb[x, z] - y < 9 and y - g >= 3: air_under[x, z] = True; low[x, z] = np.nan if K[x, z, g] == WATER else g + 1
bridge = span & (zz < 1200) & (G > 14)                          # Princes Bridge, piers and all
tunnel = ndi.binary_opening(ndi.binary_closing(air_under & (zz > 1200), iterations=2) & done, iterations=2)
deck = (ndi.binary_opening(bridge, iterations=2) & (ndi.maximum_filter(air_under, (1, 31)) | ndi.maximum_filter(air_under, (31, 1)))) | tunnel
fill_low = ndi.distance_transform_edt(np.isnan(low), return_distances=False, return_indices=True)
low = np.where(tunnel & np.isnan(low), low[tuple(fill_low)], low)
print('deck cells: bridge', (deck & ~tunnel).sum(), 'tunnel', tunnel.sum(), np.argwhere(tunnel).min(0) + (X0, Z0), np.argwhere(tunnel).max(0) + (X0, Z0))

# ---- smooth heights: neighbours half a metre or a metre apart are one slope, bigger steps stay steps ----
def smooth(h, ok, rounds=160, limit=1.05):
    h0 = np.where(ok, h, 0.); h = h0.copy()
    cs = []
    for ax in (0, 1):
        d = np.abs(np.diff(h0, axis=ax)) <= limit
        a = ok[1:, :] & ok[:-1, :] if ax == 0 else ok[:, 1:] & ok[:, :-1]
        cs.append((d & a).astype(float))
    for _ in range(rounds):
        f = np.zeros_like(h)
        for ax, c in enumerate(cs):
            q = np.diff(h, axis=ax) * c
            if ax == 0: f[:-1] += q; f[1:] -= q
            else: f[:, :-1] += q; f[:, 1:] -= q
        h = np.clip(h + f * .24, h0 - 1.1, h0 + 1.1)
    return h
deck_y = smooth(np.where(deck, G, 0), done)
land_ok = done & ~deck
sm = smooth(np.where(done, G, 0), done)
land = np.where(land_ok, sm, np.nan)
land = np.where(deck & ~np.isnan(low), low, land)
land = np.where(np.isnan(land) & (river | deck), 31 - YB - 5., land)
land = np.where(np.isnan(land) & pond, water_y - .0, land)
cls = np.where(deck, np.where(np.isnan(low), WET, WALK), cls); cls = np.where(river & ~(land_ok), WET, cls); cls = np.where(pond, WET, cls)

# ---- widen to the padded grid, and lay the ground under buildings and beyond the edge ----
P = PAD
def pad(a, v): return np.pad(a, P, constant_values=v)
land, cls, deck, deck_y, done, inside_, pond, river, sm = pad(land, np.nan), pad(cls, 0), pad(deck, False), pad(deck_y, 0.), pad(done, False), pad(inside, False), pad(pond, False), pad(river, False), pad(sm, 0.)
GX, GZ = land.shape
px = np.arange(GX)[:, None] + X0 - P; pz = np.arange(GZ)[None, :] + Z0 - P
# the river runs on past both ends
def inside_poly(pts):
    m = np.zeros((GX, GZ), bool); x = px + .5; z = pz + .5
    for (ax, az), (bx, bz) in zip(pts, pts[1:] + pts[:1]):
        if az == bz: continue
        m ^= ((az > z) != (bz > z)) & (x < (bx - ax) * (z - az) / (bz - az) + ax)
    return m
ro = (inside_poly([(342, 994), (-110, 925), (-110, 1035), (4, 1068), (150, 1052), (342, 1006)]) | inside_poly([(805, 1115), (990, 1160), (990, 1246), (828, 1181)])) & ~inside_
land = np.where(ro, 31 - YB - 5., land); cls = np.where(ro, WET, cls)
known = ~np.isnan(land)
base = known & (cls != WET)
ii = ndi.distance_transform_edt(~base, return_distances=False, return_indices=True)
fill = land[tuple(ii)]
for s in (12, 6, 3, 1.5): fill = np.where(known, np.where(base, land, fill), ndi.gaussian_filter(np.where(base, land, fill), s))
land = np.where(known, land, fill); street = ndi.gaussian_filter(np.where(base, land, fill), 4)
outside = ~inside_ & ~ro

land = np.where(outside, np.maximum(land, 14.5), land)

# ---- the roads a car can use: straight pieces between junctions ----
exec(open(__file__.rsplit('/', 1)[0] + '/roads.py').read())     # NODES, ROADS
asph = np.isin(cls, (ROAD, TRACK))
def at(a, x, z): return a[int(np.clip(round(x - X0 + P), 0, GX - 1)), int(np.clip(round(z - Z0 + P), 0, GZ - 1))]
def lay(pts, step=4.):
    out = []
    for a, b in zip(pts, pts[1:]):
        a, b = np.array(a, float), np.array(b, float); n = max(1, int(np.hypot(*(b - a)) / step))
        out += [a + (b - a) * i / n for i in range(n)]
    return np.array(out + [np.array(pts[-1], float)])
smid = np.where(deck, deck_y, land)
lanes_y = {}; node_y = {k: [] for k in NODES}; laid = []
for r in ROADS:
    c = lay([NODES[r['a']]] + r['via'] + [NODES[r['b']]])
    d = np.gradient(c, axis=0); d /= np.hypot(d[:, 0], d[:, 1])[:, None]; nrm = np.stack([-d[:, 1], d[:, 0]], 1)
    if r.get('snap'):                                            # find the middle of the carriageway
        off = []
        for q, m in zip(c, nrm):
            hit = [t for t in np.arange(-13, 13.1, .5) if at(asph, *(q + m * t))]
            run = [t for t in hit if abs(t) < 13]; off.append(np.mean(run) if 6 < len(run) < 50 else 0)
        off = ndi.gaussian_filter1d(ndi.median_filter(np.array(off), 9), 3); off *= np.clip(np.minimum(np.arange(len(c)), np.arange(len(c))[::-1]) / 5., 0, 1); c = c + nrm * off[:, None]
    ref = land if r.get('low') else smid
    y = np.array([np.median([at(ref, *(q + m * t)) for t in (-r['hw'] * .7, -r['hw'] * .45, r['hw'] * .45, r['hw'] * .7)]) for q, m in zip(c, nrm)])
    y = ndi.gaussian_filter1d(ndi.median_filter(y, 9, mode='nearest'), 3.5, mode='nearest')
    r['c'], r['y'] = c, y; node_y[r['a']].append(y[0]); node_y[r['b']].append(y[-1])
node_y = {k: float(np.mean(v)) for k, v in node_y.items() if v}
for r in ROADS:
    n = len(r['y']); t = np.arange(n) * 4.
    r['y'] += (node_y[r['a']] - r['y'][0]) * np.exp(-(t / 30) ** 2) + (node_y[r['b']] - r['y'][-1]) * np.exp(-((t[::-1]) / 30) ** 2)
from scipy.spatial import cKDTree
num = np.zeros((GX, GZ)); den = np.zeros((GX, GZ)); num2 = num.copy(); den2 = den.copy(); clear = np.zeros((GX, GZ), bool); tramway = np.zeros((GX, GZ), bool); core_road = np.zeros((GX, GZ), bool)
cells = np.stack([(px + .0).repeat(GZ, 1).ravel(), (pz + .0).repeat(GX, 0).ravel()], 1)
for r in ROADS:
    f = lay([tuple(q) for q in r['c']], .5); fy = np.interp(np.linspace(0, len(r['y']) - 1, len(f)), np.arange(len(r['y'])), r['y'])
    dd, i = cKDTree(f).query(cells, distance_upper_bound=r['hw'] + .5); ok = dd < r['hw'] + .5; w = np.zeros(len(cells)); v = w.copy()
    w[ok] = 1 / (dd[ok] + .3) ** 2; v[ok] = fy[i[ok]]; w = w.reshape(GX, GZ); v = v.reshape(GX, GZ); ok = ok.reshape(GX, GZ)
    up = ok & deck & (not r.get('low'))
    num += np.where(ok & ~up, w * v, 0); den += np.where(ok & ~up, w, 0); num2 += np.where(up, w * v, 0); den2 += np.where(up, w, 0)
    core_road |= ok
    keep = (dd.reshape(GX, GZ) < 3.3) & ok if r.get('tram') else np.zeros_like(ok)
    tramway |= keep; clear |= ok & ~keep
clear |= core_road & (ndi.uniform_filter(core_road.astype(float), 3) > 0) & ~tramway
def bend(h, num, den, where):                                    # move the footways along with the road beside them
    on = den > 0; tgt = np.where(on, num / np.maximum(den, 1e-9), 0); D = np.where(on, tgt - h, 0)
    dist, ind = ndi.distance_transform_edt(~on, return_indices=True); e = np.clip(D[tuple(ind)], -1.5, 1.5) * np.clip(1 - (dist - 1) / 14, 0, 1)
    return np.where(on, tgt, h + np.where(where, e, 0))
land = bend(land, num, den, (cls != WET) & (cls != 0) | outside)
deck_y = bend(deck_y, num2, den2, deck)
cls = np.where((den > 0) & ~np.isin(cls, (TRACK,)), ROAD, cls); cls = np.where(tramway & (cls == ROAD) & ~deck, TRACK, cls)
dcls = np.where(deck & (den2 > 0), np.where(tramway, TRACK, ROAD), np.where(deck, WALK, 0))
cls = np.where(outside & (cls == 0), WALK, cls)
paved = np.isin(cls, (ROAD, TRACK)); near = ndi.distance_transform_edt(~core_road) < 14
kerb = ~paved & (cls != WET) & near
land = np.where(kerb, land + .14, land); deck_y = np.where(deck & (den2 == 0), deck_y + .14, deck_y)
grow = lambda m, n=1: ndi.binary_dilation(m, iterations=n)

# ---- what stands on the ground ----
def padv(a): return np.pad(a, ((P, P), (P, P), (0, 0)))
Kp = padv(K); SOL = padv(solid); TREE = padv(tree); BASE = pad(Gb, 0); IY = np.arange(NY)
below = np.where(done[..., None], IY <= BASE[..., None], IY + 1 <= land[..., None] + .01)
lowfloor = np.floor(land)
below = np.where(deck[..., None], (IY + .5 < land[..., None]) | ((IY > BASE[..., None] - 1) & (IY <= BASE[..., None])), below)
SOL &= ~below; THINV = (Kp == THIN) & ~below; HEDGE = (Kp == LEAF) & ~below
level = np.where(deck, deck_y, land)
room = (IY > level[..., None] - 1.2) & (IY < level[..., None] + 6)
lowroom = (IY > land[..., None] - 1.2) & (IY < land[..., None] + 4.6) & deck[..., None]
for m in (SOL, THINV, HEDGE): m &= ~((clear | tramway)[..., None] & (room | lowroom))   # the trams of the model go too: the game puts up its own
# trees
leafs = TREE & (Kp == LEAF) & ~below; trunk = TREE & (Kp == LOG) & ~below
lo = np.where(trunk.any(2), np.argmax(trunk, 2), 999); foot = (lo - land < 2.6) & (done | outside) & ~core_road & ~deck
lab, n = ndi.label(foot, np.ones((3, 3))); pts = np.array(ndi.center_of_mass(foot, lab, range(1, n + 1))) if n else np.zeros((0, 2))
crown = np.argwhere(leafs.any(2)); topy = np.where(leafs.any(2), NY - np.argmax(leafs[:, :, ::-1], 2), 0)
trees = [tuple(p) for p in pts]
def covered(t): return cKDTree(np.array(t)).query(crown)[0] if t else np.full(len(crown), 99.)
dcov = covered(trees); left = crown[dcov > 5.5]
for q in left[np.argsort(-topy[left[:, 0], left[:, 1]])]:
    if not trees or min((q[0] - t[0]) ** 2 + (q[1] - t[1]) ** 2 for t in trees) > 36:
        a, b = q
        if (done[a, b] or outside[a, b]) and not core_road[a, b] and not deck[a, b] and cls[a, b] != WET and topy[a, b] - land[a, b] > 3.2: trees.append((float(a), float(b)))
own = cKDTree(np.array(trees)); dist, who = own.query(crown); treeout = []
for i, (a, b) in enumerate(trees):
    mine = crown[(who == i) & (dist < 8)]
    if len(mine) < 4: continue
    h = topy[mine[:, 0], mine[:, 1]].max() - land[int(a), int(b)]; rad = np.sqrt(len(mine) / np.pi)
    if h > 2.5: treeout.append((a, b, min(h, 24.), np.clip(rad, 1.5, 8.)))
gone = np.zeros((GX, GZ), bool); q = crown[dist < 9]; gone[q[:, 0], q[:, 1]] = True
HEDGE &= ~(TREE & gone[..., None]); HEDGE &= ndi.uniform_filter(HEDGE.astype(np.float32), 3) > .25
print('trees', len(treeout), 'hedge blocks', HEDGE.sum(), 'thin', THINV.sum())
M = padv(mats[V]) ; HALF = padv(half[V]) | (padv(step[V]) & (IY < level[..., None] + 6)); M = np.where(HEDGE, PAL['hedge'], M); full = SOL | HEDGE
# rooms are closed: air is open within a few metres of the open sky only
airy = ~full & (IY + 1 > land[..., None]); above = np.cumsum(full[:, :, ::-1], 2)[:, :, ::-1] == 0
lit = airy & (above | (deck[..., None] & (IY < deck_y[..., None] - 1)) | ((clear | tramway)[..., None] & (room | lowroom)))   # a road under a building is no room
reach = lit.copy()
for _ in range(4): reach = ndi.binary_dilation(reach) & airy
shut = airy & ~reach & inside_[..., None]
M = np.where(shut, np.where((IY - land[..., None] < 3.7) & (IY - land[..., None] > -1), PAL['shop'], PAL['dark']), M); full |= shut
seen = ndi.binary_dilation(reach) & full; M = np.where(full & ~seen, PAL['core'], M); HALF &= seen
full &= inside_[..., None] | HEDGE
print('solid blocks', full.sum(), 'seen', seen.sum())
exec(open(__file__.rsplit('/', 1)[0] + '/buildings.py').read())   # HOUSES, OUTLINES; takes those buildings out of the columns
def vint(o, v):
    while v > 127: o.append(v & 127 | 128); v >>= 7
    o.append(v)
def columns(full, M, HALF, sink):
    cnt, gaps, lens, ms = bytearray(), bytearray(), bytearray(), bytearray(); total = 0
    any_ = full.any(2)
    for z in range(GZ):
        for x in range(GX):
            if not any_[x, z]: cnt.append(0); continue
            f = full[x, z]; ys = np.flatnonzero(f); m = M[x, z]; hf = HALF[x, z]; runs = []
            for y in ys.tolist():
                v = int(m[y]); a = 2 * y; b = a + (1 if hf[y] else 2)
                if runs and runs[-1][1] == a and (runs[-1][2] == v or v == 0 or runs[-1][2] == 0): runs[-1][1] = b; runs[-1][2] = runs[-1][2] or v
                else: runs.append([a, b, v])
            if sink:
                g = land[x, z] * 2
                if runs[0][0] < g + 2.5: runs[0][0] = max(0, min(runs[0][0], int(g) - 3))
            c = 0; vint(cnt, len(runs)); total += len(runs)
            for a, b, v in runs: vint(gaps, a - c); vint(lens, b - a); ms.append(v); c = b
    print('runs', total); return cnt, gaps, lens, ms
cols = columns(full, M, HALF, True); thin = columns(THINV & (reach | above), padv(mats[V]), np.zeros_like(HALF), False)

# ---- beyond the edge ----
rng = np.random.default_rng(3051); boxes = []
EDGE = [((330, 163), (338, 1003), 'city'), ((3, 1068), (81, 1286), 'city'), ((81, 1286), (131, 1356), 'city'), ((131, 1356), (326, 1487), 'city'), ((326, 1487), (446, 1552), 'city'), ((446, 1552), (601, 1556), 'city'),
        ((807, 1118), (799, 164), 'city'), ((799, 164), (330, 163), 'city'), ((601, 1528), (870, 1284), 'park')]
wet = np.where(cls == WET, True, False); wide = grow(ro | (river & inside_), 9)
def cell(x, z): return int(round(x - X0 + P)), int(round(z - Z0 + P))
for (ax, az), (bx, bz), what in EDGE:
    a, b = np.array((ax, az), float), np.array((bx, bz), float); L = np.hypot(*(b - a)); d = (b - a) / L; n = np.array((-d[1], d[0]))   # n points away from the city
    if what == 'park': continue
    for row in range(8):
        o = 6 + row * 38 + (0 if row < 1 else 6); s = -o * .9 if row else 0.; end = L + (o * .9 if row else 0)
        while s < end:
            w = rng.uniform(15, 30) if row < 2 else rng.uniform(22, 38); dp = rng.uniform(20, 27)
            if s + w > end + 6: break
            q = a + d * (s + w / 2) + n * (o + dp / 2); s += w + (0 if rng.random() < .8 else 3)
            cx, cz = cell(*q); ok = True
            for u in (-w / 2, 0, w / 2):
                for v in (-dp / 2, 0, dp / 2):
                    i, j = cell(*(q + d * u + n * v))
                    if 0 <= i < GX and 0 <= j < GZ and (inside_[i, j] or wide[i, j] or cls[i, j] == WET): ok = False
                    X, Z = q + d * u + n * v
                    if (X < 335 and 905 < Z < 1075 and X < 345) or (X > 800 and 1090 < Z < 1270) or (X > 612 and Z > 1180): ok = False
            if not ok: continue
            h = rng.uniform(11, 26) if row == 0 else rng.uniform(14, 60)
            if rng.random() < (.10 if row == 0 else .25): h *= rng.uniform(1.6, 3.2)
            i, j = min(max(cx, 0), GX - 1), min(max(cz, 0), GZ - 1); g = land[i, j]
            boxes.append((q[0], q[1], w / 2, dp / 2, np.arctan2(d[1], d[0]), g, h, int(rng.integers(0, 256)), row))
print('backdrop', len(boxes))
np.savez(W + '/stage2.npz', land=land, cls=cls, deck=deck, deck_y=deck_y, dcls=dcls, inside=inside_, outside=outside, clear=clear, tramway=tramway, trees=np.array(treeout), boxes=np.array(boxes))

# ---- pack: x and z from the crossing of Swanston and Collins Streets, y from the sea ----
ORGX, ORGZ, ORGY = X0 - P - CX, Z0 - P - CZ, YB - SEA
cls2 = np.where(outside & (px > 595) & (pz > 1170) & (cls != WET), GRASS, cls)
flags = cls2 | (outside << 4) | (deck << 5)
def heights(h, keep):
    q = np.round((h + ORGY) * 32).astype(np.int32); q = np.where(keep, q, 0); p = q.copy(); p[1:, 1:] -= q[:-1, 1:] + q[1:, :-1] - q[:-1, :-1]; p[0, 1:] -= q[0, :-1]; p[1:, 0] -= q[:-1, 0]
    u = ((p << 1) ^ (p >> 31)).astype(np.uint32).T.ravel(); o = bytearray(); [vint(o, int(v)) for v in u]; return bytes(o)
di = np.argwhere(deck); bx0, bz0 = di.min(0); bx1, bz1 = di.max(0) + 1
def i16(rows): return np.round(np.array(rows)).astype('<i2').T.tobytes()
tr = sorted(treeout, key=lambda t: (int(t[1]) // 32, t[0]))
parts = [np.array([GX, GZ, 2 * NY, bx0, bz0, bx1 - bx0, bz1 - bz0, len(tr), len(boxes)], '<i4').tobytes(), heights(land, np.ones_like(deck)), flags.astype(np.uint8).T.tobytes(),
         heights(deck_y[bx0:bx1, bz0:bz1], deck[bx0:bx1, bz0:bz1]), (dcls * deck)[bx0:bx1, bz0:bz1].astype(np.uint8).T.tobytes(), *map(bytes, cols), *map(bytes, thin),
         i16([((t[0] + .5) * 10, (t[1] + .5) * 10, t[2] * 10, t[3] * 10) for t in tr]),
         i16([((b[0] - CX) * 10, (b[1] - CZ) * 10, b[2] * 10, b[3] * 10, b[4] * 1000, (b[5] + ORGY) * 32, b[6] * 10, b[7], b[8]) for b in boxes])]
raw = b''.join(len(p).to_bytes(4, 'little') + p for p in parts)
z = zlib.compressobj(9, zlib.DEFLATED, -15); z = z.compress(raw) + z.flush()
print('raw', len(raw), [len(p) for p in parts], 'deflate', len(z), 'lzma', len(lzma.compress(raw, preset=9 | lzma.PRESET_EXTREME)))
def cxx():
    o = ['// Made by tools/melbourne/convert.py from the Mini-Melbourne world. Do not edit: change the converter.',
         '// Origin of the grid, in metres, and the packed data: raw deflate, in base 85 (digits from 35 up, without the backslash).',
         'static const int MEL_X0 = %d, MEL_Z0 = %d, MEL_RAW = %d, MEL_ZIP = %d;' % (ORGX, ORGZ, len(raw), len(z)), 'static const float MEL_Y0 = %.2ff;' % ORGY, 'enum MelMat {']
    o += ['  MM_%s,' % k.upper() for k in PAL] + ['  MM_COUNT', '};']
    o += ['struct MelNode {', '  float x, y, z;', '};', 'struct MelRoad {', '  const char *name;', '  int a, b, kind, tram;', '  float hw;', '  std::vector<vec3> p;', '};']
    ids = {k: i for i, k in enumerate(NODES)}
    o.append('static const MelNode MEL_NODE[] = {'); o += ['    {%.1ff, %.2ff, %.1ff},  // %s' % (x - CX, node_y[k] + ORGY, zz_ - CZ, k) for k, (x, zz_) in NODES.items()]; o.append('};')
    o.append('static const std::vector<MelRoad> &melRoads() {'); o.append('  static const std::vector<MelRoad> r = {')
    for r in ROADS:
        c, y = r['c'], r['y']; keep = [0]
        for i in range(1, len(c) - 1):                           # drop points that a straight line would pass through
            a, b = keep[-1], i + 1; t = (np.arange(a, b + 1) - a) / (b - a); e = np.abs(y[a:b + 1] - (y[a] + (y[b] - y[a]) * t)).max(); g = np.hypot(*(c[a:b + 1] - (c[a] + (c[b] - c[a]) * t[:, None])).T).max()
            if e > .05 or g > .12: keep.append(i)
        keep.append(len(c) - 1); o.append('      {"%s", %d, %d, %d, %d, %.1ff, {%s}},' % (r['name'], ids[r['a']], ids[r['b']], r['kind'], bool(r.get('tram')), r['hw'], ', '.join('{%.1ff, %.2ff, %.1ff}' % (c[i][0] - CX, y[i] + ORGY, c[i][1] - CZ) for i in keep)))
    o += ['  };', '  return r;', '}', '// The ordinary buildings: the game puts up its own kind in their place. b: parts of one building share it. y: the footway, h: height above it.',
          '// glass: percent, tint: M_CURTAIN style. Its outline is corner .. corner + n of MEL_CORNER; face: what the wall from there to the next looks at.',
          'struct MelHouse {', '  float y, h;', '  uint8_t glass, tint;', '  unsigned wall;', '  int b, corner, n;', '};', 'struct MelCorner {', '  float x, z;', '  uint8_t face;', '};', 'static const MelHouse MEL_HOUSE[] = {']
    c = 0
    for h, l in zip(HOUSES, OUTLINES): o.append('    {%.2ff, %.1ff, %d, %d, 0x%06x, %d, %d, %d},' % (*h, c, len(l))); c += len(l)
    cs = ['{%g, %g, %d}' % q for l in OUTLINES for q in l]; o += ['};', 'static const MelCorner MEL_CORNER[] = {'] + ['    ' + ', '.join(cs[i:i + 10]) + ',' for i in range(0, len(cs), 10)] + ['};', 'static const char *const MEL_DATA[] = {']
    w = np.frombuffer(z + b'\0' * (-len(z) % 4), '>u4').astype(np.uint64); dg = np.zeros((len(w), 5), np.uint8)
    for i in range(4, -1, -1): dg[:, i] = w % 85 + 35; w //= 85
    dg = np.where(dg >= 92, dg + 1, dg).astype(np.uint8); t = dg.tobytes().decode()
    o += ['    R"(%s)",' % t[i:i + 160].replace(')"', ')" R"(') if False else '    R"~(%s)~",' % t[i:i + 160] for i in range(0, len(t), 160)] + ['};', '']
    open(OUT, 'w').write('\n'.join(o))
cxx(); print('wrote', OUT)
