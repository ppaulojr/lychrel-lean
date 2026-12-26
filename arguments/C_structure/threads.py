# Item 3: which small seeds merge into 196's trajectory ("thread")?  Quick classification of x <= N.
# For each x: iterate F until (a) a palindrome appears (k >= 1), (b) an iterate is already known to belong
# to a thread, or (c) CAP steps pass (then x seeds a new thread).  Thread iterates are stored up to CAP steps.
import sys, time
N = int(sys.argv[1]); CAP = int(sys.argv[2])
def F(x): return x + int(str(x)[::-1])
def ispal(x): s = str(x); return s == s[::-1]
owner = {}            # iterate value -> thread seed
threads = {}          # seed -> list of members x <= N that joined
pal_by = 0; t0 = time.time()
# 196's thread first (so it is labelled 196 even if a smaller seed merged later -- none smaller exists anyway)
for x in range(1, N + 1):
    if x in owner:                      # x itself is an iterate of a thread
        threads[owner[x]].append(x); continue
    y = x; path = [x]; hit = None; pal = False
    for k in range(1, CAP + 1):
        y = F(y)
        if y in owner: hit = owner[y]; break
        if ispal(y): pal = True; break
        path.append(y)
    if pal: pal_by += 1; continue
    if hit is None:                     # new thread, store its iterates
        hit = x; threads[x] = []
        for v in path: owner[v] = x
    else:
        for v in path: owner[v] = hit   # small cost; lets later seeds stop early
    threads[hit].append(x)
nth = len(threads); mem196 = threads.get(196, [])
print(f"x <= {N}: reach palindrome within {CAP} steps or merge: palindromic {pal_by}; non-palindromic {N - pal_by} in {nth} threads; {time.time()-t0:.1f}s")
print("196 thread members <= N:", len(mem196), " first:", mem196[:40])
big = sorted(threads.items(), key=lambda kv: -len(kv[1]))
print("thread seeds (smallest member) and sizes, largest first:", [(s, len(m)) for s, m in big[:15]])
print("first 25 thread seeds:", sorted(threads)[:25])
