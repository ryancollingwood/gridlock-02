# The roads of the model, traced from above. World blocks: x east, z south. hw: half the carriageway; tram: tracks down the middle, kept clear of cars;
# snap: look for the true middle beside the points given; low: passes under a bridge deck. kind: 0 two-way with trams, 1 two-way, 2 one-way from a to b, 3 wide boulevard.
def _eliz(z): return 336 + (z - 215) * .0085
_EW = [('LONSDALE ST', 168., 6., 1, False), ('LITTLE BOURKE ST', 280., 3., 2, False), ('BOURKE ST', 396.5, 8.5, 0, True), ('LITTLE COLLINS ST', 512., 3., 2, False),
       ('COLLINS ST', 628.5, 9., 0, True), ('FLINDERS LANE', 745., 3., 2, False), ('FLINDERS ST', 861.5, 10.5, 0, True)]
NODES, ROADS = {}, []
for i, (n, z, hw, kind, tram) in enumerate(_EW):
    NODES['E%d' % i] = (_eliz(z), z); NODES['S%d' % i] = (565.5, z); NODES['R%d' % i] = (797.5, z)
for i, (n, z, hw, kind, tram) in enumerate(_EW):
    a, b = ('E', 'S') if i != 3 else ('S', 'E')
    for a, b in ((('E', 'S'), ('S', 'R')) if i != 3 else (('R', 'S'), ('S', 'E'))): ROADS.append(dict(name=n, a=a + str(i), b=b + str(i), via=[], hw=hw, kind=kind, tram=tram))
for i in range(6):
    for c, n, hw, kind, tram in (('E', 'ELIZABETH ST', 6., 1, False), ('S', 'SWANSTON ST', 8.5, 0, True), ('R', 'RUSSELL ST', 6.5, 1, False)):
        ROADS.append(dict(name=n, a=c + str(i), b=c + str(i + 1), via=[], hw=hw, kind=kind, tram=tram))
NODES.update(BLV=(566.5, 1541.), QUAY=(40., 1168.), RND=(269., 1173.), SGN=(270., 1112.), CITYW=(103., 1294.), SOU=(272., 1262.), STU=(478., 1236.), CON=(394., 1247.), FAWW=(164., 1356.), FAWE=(357., 1321.),
             KAVW=(250., 1425.), KAVE=(322., 1382.), KST=(412., 1366.), STUS=(344., 1475.), NW=(24., 1105.), ALEX=(768., 1366.), SKS=(568.5, 1160.))
def _r(name, a, b, via=(), hw=6., kind=1, **k): ROADS.append(dict(name=name, a=a, b=b, via=list(via), hw=hw, kind=kind, snap=True, **k))
_r('PRINCES BRIDGE', 'S6', 'SKS', [(565.5, 885.), (568.8, 1010.)], 10., 0, tram=True); ROADS[-1]['snap'] = False
_r('ST KILDA RD', 'SKS', 'BLV', [(568.5, 1500.)], 12., 0, tram=True); ROADS[-1]['snap'] = False
_r('SOUTHBANK BLVD', 'NW', 'QUAY'); _r('SOUTHBANK BLVD', 'QUAY', 'CITYW', [(62., 1215.), (87., 1275.)])
_r('SOUTHBANK BLVD', 'CITYW', 'FAWW', [(120., 1318.)]); _r('SOUTHBANK BLVD', 'FAWW', 'KAVW'); _r('SOUTHBANK BLVD', 'KAVW', 'STUS')
_r('SOUTHBANK BLVD', 'STUS', 'BLV', [(445., 1536.), (470., 1542.)])
_r('RIVERSIDE QUAY', 'QUAY', 'RND'); _r('SOUTHGATE AV', 'SGN', 'RND'); _r('SOUTHGATE AV', 'RND', 'SOU'); _r('CITY RD', 'CITYW', 'SOU', hw=8.); _r('CITY RD', 'SOU', 'CON', hw=8.)
_r('CITY RD', 'CON', 'STU', hw=8.); _r('ALEXANDRA AV', 'STU', 'ALEX', [(505., 1232.), (545., 1236.), (604., 1254.), (650., 1277.), (710., 1317.)], 6., low=True)
_r('FAWKNER ST', 'FAWW', 'FAWE', hw=4.); _r('KAVANAGH ST', 'KAVW', 'KAVE', [(290., 1399.)], 5.); _r('KAVANAGH ST', 'KAVE', 'KST', hw=5.)
_r('FANNING ST', 'CON', 'FAWE', hw=4.); _r('FANNING ST', 'FAWE', 'KAVE', hw=4.); _r('STURT ST', 'STU', 'KST', [(440., 1290.), (428., 1340.)]); _r('STURT ST', 'KST', 'STUS', hw=8.)
