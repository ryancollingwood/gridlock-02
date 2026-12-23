# Finds the ordinary buildings of the city grid, so that the game can put up its own kind of building in their place. Runs inside convert.py.
# A building is a patch of roof of about one height. It is squared up into a few rectangles; its height, colour and share of glass are read off its walls, and
# each side is told apart by what lies in front of it: a street, a lane, or a neighbour. Landmarks and buildings that are not made of rectangles stay as they are.
GRIDX, GRIDZ = (344, 792), (168, 853)                             # the blocks between Elizabeth, Russell, Lonsdale and Flinders Streets
KEEP = [(583, 745, 652, 846), (578, 536, 640, 618), (742, 556, 788, 612), (522, 586, 560, 620), (578, 632, 616, 744)]   # St Paul's, Town Hall, Scots' Church, Manchester Unity, City Square
SHAPES = dict(glass={'dark': 3, 'blue': 5, 'teal': 0, 'grey': 2, 'bronze': 1, 'green': 4})
WALLS = dict(white=0xd6d2c6, cream=0xd2c49e, silver=0xb0b2ae, stone=0x9a968c, slate=0x6a6e70, black=0x3a3c40, brick=0x8a4634, clay=0xa06a4c, brown=0x6a4a3a, tan=0xb49a78, wood=0x9a7a56, yellow=0xc8b070,
             navy=0x4a5470, olive=0x6e7450, sky=0x9ab0b8, cyan=0x7a9c9a, orange=0xb47a50, red=0x94483a, pink=0xb89088, metal=0x9aa0a2, sand=0xc4b48c, bluestone=0x5e6266)
STREET, AVENUE, PARTY, REAR, INNER = 2, 3, 0, 1, 4                # as enum Face in 04_lot_plans.inc

def houses():
    xs, zs = slice(GRIDX[0] - X0 + P, GRIDX[1] - X0 + P), slice(GRIDZ[0] - Z0 + P, GRIDZ[1] - Z0 + P)
    F = full[xs, zs]; mt = M[xs, zs]; ground = land[xs, zs]; road = core_road[xs, zs]; nx, nz = F.shape[:2]
    roof = np.where(F.any(2), NY - np.argmax(F[:, :, ::-1], 2), 0).astype(float); tall = roof - ground
    ok = (tall > 5) & (F.sum(2) > .5 * tall) & ~road
    kept = np.zeros((nx, nz), bool)
    for a, b, c, d in KEEP: kept[max(0, a - GRIDX[0]):max(0, c - GRIDX[0]), max(0, b - GRIDZ[0]):max(0, d - GRIDZ[0])] = True
    ok &= ~kept; h = np.where(ok, ndi.median_filter(np.where(ok, roof, 0), 5), 0); ok &= h > 0
    # patches of one height: cells joined to neighbours less than 2 m higher or lower, small patches to the neighbour they share most of their edge with
    lab = np.zeros((nx, nz), int); n = 0
    for lo in range(int(h[ok].min()), int(h.max()) + 1, 3):
        l, k = ndi.label(ok & (h >= lo) & (h < lo + 3) & (lab == 0)); lab = np.where(l > 0, l + n, lab); n += k
    for least in (12, 30, 70):
        size = np.bincount(lab.ravel(), minlength=n + 1); med = np.array([0.] + list(ndi.median(h, lab, range(1, n + 1))))
        share = {}
        for a, b in ((lab[1:], lab[:-1]), (lab[:, 1:], lab[:, :-1])):
            m = (a != b) & (a > 0) & (b > 0)
            for p, q in zip(a[m].tolist(), b[m].tolist()): share.setdefault(p, {}).setdefault(q, 0); share[p][q] += 1; share.setdefault(q, {}).setdefault(p, 0); share[q][p] += 1
        to = np.arange(n + 1)
        for i in np.argsort(size):
            if i and 0 < size[i] < least and i in share: to[i] = max(share[i], key=lambda j: share[i][j] / (1 + .1 * abs(med[i] - med[j])))
        for _ in range(6): to = to[to]
        lab = to[lab]
    own = np.zeros((nx, nz), int); out = []; gone = np.zeros((nx, nz), bool)
    def biggest(m):                                               # the largest rectangle in a mask
        best = (0,); up = np.zeros(m.shape[1], int)
        for i in range(m.shape[0]):
            up = np.where(m[i], up + 1, 0); st = []
            for j in range(m.shape[1] + 1):
                v = up[j] if j < m.shape[1] else 0; s = j
                while st and st[-1][1] >= v:
                    s, u = st.pop(); w = j - s
                    if min(u, w) >= 5 and u * w > best[0]: best = (u * w, i - u + 1, s, i + 1, j)
                st.append((s, v))
        return best
    for r, box in enumerate(ndi.find_objects(lab), 1):
        if box is None: continue
        b = tuple(slice(max(0, s.start - 3), s.stop + 3) for s in box); m0 = lab[b] == r; area = m0.sum()
        if area < 45: gone[b] |= m0; continue
        m = ndi.binary_closing(np.pad(m0, 4), np.ones((5, 5)))[4:-4, 4:-4] & ((lab[b] == r) | ~ok[b]) & ~road[b] & (own[b] == 0) & ~kept[b]; got = []; left = m.copy()
        while len(got) < 7:
            q = biggest(left)
            if q[0] < max(28, .05 * area): break
            got.append(q[1:]); left[q[1]:q[3], q[2]:q[4]] = False
        cover = sum((m0[a:c, z:d]).sum() for a, z, c, d in got) / area
        if cover < .62: continue                                   # not a building of rectangles
        gone[b] |= m0; ho = float(np.median(roof[b][m0]))
        for a, z, c, d in got:
            a += b[0].start; c += b[0].start; z += b[1].start; d += b[1].start; own[a:c, z:d] = len(out) + 1; out.append(dict(r=[a, z, c, d], b=r, top=float(np.median(roof[a:c, z:d]))))
    # what the squaring up left open between neighbours is shared out
    for _ in range(6):
        for i, o in enumerate(out, 1):
            a, z, c, d = o['r']
            for side, s in enumerate(((slice(a - 1, a), slice(z, d)), (slice(c, c + 1), slice(z, d)), (slice(a, c), slice(z - 1, z)), (slice(a, c), slice(d, d + 1)))):
                if s[0].start < 0 or s[1].start < 0 or s[0].stop > nx or s[1].stop > nz: continue
                if (own[s] == 0).all() and gone[s].mean() > .5 and not road[s].any() and not kept[s].any():
                    own[s] = i; o['r'][(0, 2, 1, 3)[side]] += (-1, 1, -1, 1)[side]
    a = np.array([[o['r'][0], o['r'][1], o['r'][2], o['r'][3]] for o in out]); tops = np.array([0.] + [o['top'] for o in out]); part = np.array([0] + [o['b'] for o in out])
    G = [n for n in PAL]; glass = [PAL[k] for k in SHAPES['glass']]
    wide = np.zeros((nx, nz), bool)
    for r in ROADS:
        if r['hw'] > 7:
            for q in r['c']:
                i, j = int(q[0] - GRIDX[0]), int(q[1] - GRIDZ[0]); w = int(r['hw']) + 1; wide[max(0, i - w):max(0, i + w), max(0, j - w):max(0, j + w)] = True
    rng = np.random.default_rng(31); table = []; sides = []
    def beyond(i, o, x, z, dx, dz):                               # what a side looks at from this cell
        q = own[x + dx, z + dz] if 0 <= x + dx < nx and 0 <= z + dz < nz else 0
        if q: return INNER if part[q] == part[i] and abs(tops[q] - tops[i]) < 3 or tops[q] >= tops[i] - .5 else PARTY
        for k in range(1, 14):
            u, v = x + dx * k, z + dz * k
            if not (0 <= u < nx and 0 <= v < nz): return AVENUE if (dz and (GRIDZ[1] if dz > 0 else 0) > 800) else STREET
            if road[u, v]: return AVENUE if wide[u, v] else STREET
            if own[u, v] or (kept[u, v] and tall[u, v] > 5): return REAR if k > 1 else PARTY
        return REAR
    looks = {}
    for i, o in enumerate(out, 1):
        x0, z0, x1, z1 = o['r']; ring = np.zeros((x1 - x0, z1 - z0), bool); ring[:2] = ring[-2:] = True; ring[:, :2] = ring[:, -2:] = True
        g = np.median(ground[x0:x1, z0:z1]); v = mt[x0:x1, z0:z1][ring]; f = F[x0:x1, z0:z1][ring]; lv = np.arange(NY); f = f & (lv > g + 5) & (lv < o['top'] - 1)
        looks.setdefault(o['b'], np.zeros(256)); looks[o['b']] += np.bincount(v[f], minlength=256)
    for i, o in enumerate(out, 1):
        x0, z0, x1, z1 = o['r']; c = looks[o['b']].copy(); c[[PAL['core'], PAL['shop'], PAL['lamp'], PAL['hedge']]] = 0; gl = c[glass].sum() / max(1, c.sum()); tint = SHAPES['glass'][G[glass[int(np.argmax(c[glass]))]]]
        c[glass] = 0; wall = WALLS.get(G[int(np.argmax(c))] if c.sum() else 'stone', 0x9a968c)
        run = [[(x, z1 - 1, 0, 1) for x in range(x0, x1)], [(x1 - 1, z, 1, 0) for z in range(z1 - 1, z0 - 1, -1)], [(x, z0, 0, -1) for x in range(x1 - 1, x0 - 1, -1)], [(x0, z, -1, 0) for z in range(z0, z1)]]
        front = []
        for s in run:
            k = [beyond(i, o, *q) for q in s]; segs = []
            for t, f in enumerate(k):
                if segs and segs[-1][1] == f: segs[-1][0] = t + 1
                else: segs.append([t + 1, f])
            j = 0
            while len(segs) > 1 and j < len(segs):                 # no scraps of wall
                w = segs[j][0] - (segs[j - 1][0] if j else 0)
                if w < 3:
                    if j + 1 < len(segs) and (j == 0 or segs[j + 1][0] - segs[j][0] >= 3): segs.pop(j)
                    else: segs[j - 1][0] = segs[j][0]; segs.pop(j)
                    j = 0; continue
                j += 1
            joined = []
            for t, f in segs:
                if joined and joined[-1][1] == f: joined[-1][0] = t
                else: joined.append([t, f])
            sides.append(joined)
            front += [ground[min(nx - 1, max(0, q[0] + 2 * q[2])), min(nz - 1, max(0, q[1] + 2 * q[3]))] for q, f in zip(s, k) if f in (STREET, AVENUE)]
        y = float(np.median(front)) if front else float(np.median(ground[x0:x1, z0:z1])); H = o['top'] - y
        if H < 4: H = 4.6
        table.append((x0 + GRIDX[0] - CX, z0 + GRIDZ[0] - CZ, x1 + GRIDX[0] - CX, z1 + GRIDZ[0] - CZ, y + ORGY_, H, int(round(gl * 100)), tint, wall, o['b']))
    yard = gone & (own == 0)
    clearing = (own > 0) | gone | (ndi.binary_dilation(own > 0, iterations=6) & ~kept & ~(lab > 0))   # awnings and signs go with their buildings
    return table, sides, (xs, zs), own > 0, yard, clearing

ORGY_ = YB - SEA
HOUSES, SIDES, (hx_, hz_), built, yard, clearing = houses()
full[hx_, hz_] &= ~clearing[..., None]; THINV[hx_, hz_] &= ~clearing[..., None]
cls[hx_, hz_] = np.where(built, 0, cls[hx_, hz_]); cls[hx_, hz_] = np.where((yard | (clearing & (cls[hx_, hz_] == 0))) & ~built, STONE, cls[hx_, hz_])
OUTLINES = []                                                    # one list of (x, z, what the wall from here on looks at) per building: south wall first, going east
for i, h in enumerate(HOUSES):
    x0, z0, x1, z1 = h[:4]; o = []
    for (x, z), (dx, dz), side in zip(((x0, z1), (x1, z1), (x1, z0), (x0, z0)), ((1, 0), (0, -1), (-1, 0), (0, 1)), SIDES[4 * i:4 * i + 4]):
        t = 0
        for e, f in side: o.append((x + dx * t, z + dz * t, f)); t = e
    OUTLINES.append(o); HOUSES[i] = h[4:10]
print('houses', len(HOUSES), 'cells', built.sum(), 'yards', yard.sum())

# South of the river nothing is square: there each patch of roof gets the convex outline round it, with at most eight corners.
SOUTH = (0, 470, 1050, 1530)
SPARED = [(135, 1130, 212, 1245), (436, 1040, 640, 1560), (380, 1390, 470, 1560)]   # the Eureka Tower, the Arts Centre and Hamer Hall, the gallery and its garden
def off_road(hull, road):                                         # cuts off what reaches over a carriageway; None if little would be left
    area = lambda p: abs(sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p)))) / 2
    whole = area(hull)
    for _ in range(4):
        a, b = (int(min(v[k] for v in hull)) for k in (0, 1)); c, d = (int(max(v[k] for v in hull)) + 1 for k in (0, 1)); a, b = max(a, 0), max(b, 0)
        X, Z = np.meshgrid(np.arange(a, min(c, road.shape[0])) + .5, np.arange(b, min(d, road.shape[1])) + .5, indexing='ij'); m = road[a:c, b:d].copy()
        for (ax, az), (bx, bz) in zip(hull, hull[1:] + hull[:1]): m &= (bx - ax) * (Z - az) - (bz - az) * (X - ax) <= 0
        lab, n = ndi.label(m, np.ones((3, 3)))
        if not n: break
        k = 1 + int(np.argmax(np.bincount(lab.ravel())[1:])); q = np.stack([X[lab == k], Z[lab == k]], 1); mid = np.mean(hull, axis=0); best = None
        for t in np.arange(0, np.pi, np.pi / 36):                  # the cut that costs least
            u = np.array((np.cos(t), np.sin(t)))
            if u @ (q.mean(0) - mid) < 0: u = -u
            s = (q @ u).min() - .9; out = []
            for p0, p1 in zip(hull, hull[1:] + hull[:1]):
                e0, e1 = np.dot(p0, u) - s, np.dot(p1, u) - s
                if e0 <= 0: out.append(p0)
                if e0 * e1 < 0: out.append((p0[0] + (p1[0] - p0[0]) * e0 / (e0 - e1), p0[1] + (p1[1] - p0[1]) * e0 / (e0 - e1)))
            if len(out) > 2 and (best is None or area(out) > area(best)): best = out
        if best is None or area(best) < .75 * whole: return None
        hull = [tuple(map(float, v)) for i, v in enumerate(best) if np.hypot(*np.subtract(v, best[i - 1])) > .8]
    while len(hull) > 8: hull.pop(int(np.argmin([area([hull[i - 1], hull[i], hull[(i + 1) % len(hull)]]) for i in range(len(hull))])))
    return hull if len(hull) > 2 else None
def wedges():
    from scipy.spatial import ConvexHull
    xs, zs = slice(SOUTH[0] - X0 + P, SOUTH[1] - X0 + P), slice(SOUTH[2] - Z0 + P, SOUTH[3] - Z0 + P)
    F = full[xs, zs]; mt = M[xs, zs]; ground = level[xs, zs]; road = core_road[xs, zs]; nx, nz = F.shape[:2]; under = deck[xs, zs]
    roof = np.where(F.any(2), NY - np.argmax(F[:, :, ::-1], 2), 0).astype(float); tall = roof - ground; ok = (tall > 6) & ~road & ~under & (F.sum(2) > .35 * tall); kept = np.zeros((nx, nz), bool)
    for a, b, c, d in SPARED: kept[max(0, a - SOUTH[0]):max(0, c - SOUTH[0]), max(0, b - SOUTH[2]):max(0, d - SOUTH[2])] = True
    h = np.where(ok, ndi.median_filter(np.where(ok, roof, 0), 5), 0); ok &= h > 0; done_ = np.zeros((nx, nz), bool); gone = np.zeros((nx, nz), bool); got = []
    seen_ = np.zeros((nx, nz), bool)
    for lo in range(int(h.max()) - 4, int(h[ok].min()) - 5, -5):  # from the top down: a tower first, then the podium round it
        l, k = ndi.label(ok & (h >= lo) & ~seen_)
        for i, b in enumerate(ndi.find_objects(l), 1):
            m = (l[b] == i) & (h[b] < lo + 5) | (l[b] == i); area = m.sum()
            if area < 90: continue
            seen_[b] |= m; c = np.argwhere(m); c = c + [b[0].start, b[1].start]
            if kept[c[:, 0], c[:, 1]].mean() > .3: continue
            q = np.concatenate([c + e for e in ([0, 0], [1, 0], [0, 1], [1, 1])]).astype(float); hull = q[ConvexHull(q).vertices]
            whole = lambda p: abs(sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p)))) / 2
            A = whole(hull); cover = ndi.binary_fill_holes(np.pad(m, 1)).sum() / A
            if cover < .74: seen_[b] &= ~m; continue               # try again lower down, with what it stands on
            hull = [tuple(v) for v in hull]
            while len(hull) > 3:
                cut = [whole([hull[i - 1], hull[i], hull[(i + 1) % len(hull)]]) for i in range(len(hull))]; j = int(np.argmin(cut))
                if len(hull) <= 8 and cut[j] > max(5, .012 * A): break
                hull.pop(j)
            if sum(hull[i][0] * hull[(i + 1) % len(hull)][1] - hull[(i + 1) % len(hull)][0] * hull[i][1] for i in range(len(hull))) > 0: hull.reverse()
            hull = off_road(hull, road)
            if hull is None: continue
            got.append((hull, float(np.median(roof[b][m])), len(got))); gone[b] |= m
    inside_any = np.zeros((nx, nz), bool); X, Z = np.meshgrid(np.arange(nx) + .5, np.arange(nz) + .5, indexing='ij'); masks = []
    for hull, top, _ in got:
        m = np.ones((nx, nz), bool)
        for (ax, az), (bx, bz) in zip(hull, hull[1:] + hull[:1]): m &= (bx - ax) * (Z - az) - (bz - az) * (X - ax) <= 0
        masks.append(m); inside_any |= m
    G = list(PAL); glass = [PAL[k] for k in SHAPES['glass']]; houses_, outlines = [], []
    for i, (hull, top, _) in enumerate(got):
        m = masks[i]; edge = m & ~ndi.binary_erosion(m, iterations=3); g = np.median(ground[m]); lv = np.arange(NY); f = F[edge] & (lv > g + 5) & (lv < top - 1)
        c = np.bincount(mt[edge][f], minlength=256).astype(float); c[[PAL['core'], PAL['shop'], PAL['lamp'], PAL['hedge']]] = 0; gl = c[glass].sum() / max(1, c.sum()); tint = SHAPES['glass'][G[glass[int(np.argmax(c[glass]))]]]; c[glass] = 0
        wall = WALLS.get(G[int(np.argmax(c))] if c.sum() else 'stone', 0x9a968c); o = []; front = []
        for (ax, az), (bx, bz) in zip(hull, hull[1:] + hull[:1]):
            L = np.hypot(bx - ax, bz - az); ux, uz = (bx - ax) / L, (bz - az) / L; ox, oz = -uz, ux; votes = np.zeros(4, int)
            for t in np.arange(.5, L, 1.):
                what = REAR
                for k in np.arange(1, 17, .7):
                    x, z = int(ax + ux * t + ox * k), int(az + uz * t + oz * k)
                    if not (0 <= x < nx and 0 <= z < nz): break
                    if road[x, z]: what = STREET; front.append(ground[min(nx - 1, max(0, int(ax + ux * t + ox * 2))), min(nz - 1, max(0, int(az + uz * t + oz * 2)))]); break
                    if inside_any[x, z] and not m[x, z]: what = PARTY if k < 3 else REAR; break
                votes[what] += 1
            o.append((round(ax + SOUTH[0] - CX, 1), round(az + SOUTH[2] - CZ, 1), int(np.argmax(votes))))
        y = float(np.median(front)) if front else float(np.median(ground[m])); outlines.append(o); houses_.append((y + ORGY_, max(4.6, top - y), int(round(gl * 100)), tint, wall, 1000 + i))
    lab, n = ndi.label(tall > 5); near = ndi.binary_dilation(gone | inside_any, iterations=5); other = (tall > 5) & ~gone & ~inside_any
    clear_ = (gone | inside_any | (near & ~other)) & ~kept & ~under
    full[xs, zs] &= ~(clear_ & ~road)[..., None]; THINV[xs, zs] &= ~clear_[..., None]
    cl = cls[xs, zs]; cls[xs, zs] = np.where(inside_any, 0, np.where(clear_ & (cl == 0), STONE, cl))
    print('wedges', len(got), 'cells', inside_any.sum(), 'left', (other & ~kept).sum()); return houses_, outlines
h_, o_ = wedges(); HOUSES += h_; OUTLINES += o_

# ---- scraps ----
# The game has lamps, wires and signs of its own: what the model has over the roads goes, and so does anything small that is left hanging in the air.
def scraps(top=120):
    global full, THINV
    lvl = level[..., None]; iy = np.arange(top)[None, None]
    over = core_road[..., None] & (iy > lvl + 3.5) & (iy < lvl + 14); THINV[..., :top] &= ~over
    f, t = full[..., :top], THINV[..., :top]; lab, n = ndi.label(f | t, np.ones((3, 3, 3), bool)); size = np.bincount(lab.ravel(), minlength=n + 1); drop = np.zeros(n + 1, bool)
    near = ndi.distance_transform_edt(~core_road) < 16
    for i, b in enumerate(ndi.find_objects(lab), 1):
        if b is None or size[i] > 500: continue
        m = lab[b] == i; g = level[b[0], b[1]]; lo = (np.where(m, np.arange(b[2].start, b[2].stop)[None, None], 999).min(2) - g)[m.any(2)].min(); tall_ = b[2].stop - b[2].start
        lamp = (M[..., :top][b][m] == PAL['lamp']).any()
        if lo > 1.5: drop[i] = True                                 # hangs in the air
        elif tall_ >= 4 and near[b[0], b[1]][m.any(2)].any() and (m.sum() < 60 or lamp) and max(b[0].stop - b[0].start, b[1].stop - b[1].start) < 14: drop[i] = True   # a lamp or a sign by the road
    d = drop[lab]; full[..., :top] &= ~d; THINV[..., :top] &= ~d
    print('scraps', drop.sum(), 'cells', d.sum())
scraps()
