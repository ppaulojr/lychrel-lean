# Layout of struct Acc in tstat.c (int64), two windows per file.
import numpy as np
M, NB, NG = 16, 20, 3
FIELDS = [('nsteps', (NG,)), ('lowcnt', (NG, M, 10)), ('highcnt', (NG, M, 10)), ('lev', (NG, M, 10, 10)),
          ('nsamp', (NG,)), ('posbin', (NG, NB, 10)), ('blev', (NG, 10, 10)), ('mlev', (NG, 10, 10)),
          ('shist', (NG, 19)), ('ss', (NG, 19, 19)), ('dd', (NG, 10, 10)), ('adj', (NG, 10, 10)),
          ('runs', (NG, 32)), ('carrybin', (NG, NB, 2))]
SIZE = sum(int(np.prod(s)) for _, s in FIELDS)
def load_acc(path):
    raw = np.fromfile(path, dtype=np.int64)
    assert raw.size == 2 * SIZE, (raw.size, SIZE)
    out = []
    for w in range(2):
        d = {}; off = w * SIZE
        for name, shp in FIELDS:
            sz = int(np.prod(shp)); d[name] = raw[off:off + sz].reshape(shp); off += sz
        out.append(d)
    return out
