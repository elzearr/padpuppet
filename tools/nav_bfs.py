#!/usr/bin/env python3
# Exact replica of focusnavigator.cpp nextFocusSpatialIndex + BFS to target.
import re, sys
from collections import deque

LOG = sys.argv[1] if len(sys.argv) > 1 else "/tmp/opencode/lt-home2/run24.log"
TARGET = int(sys.argv[2]) if len(sys.argv) > 2 else 7

# --- parse latest geometry block ---
lines = open(LOG, encoding="utf-8", errors="replace").read().splitlines()
step_re = re.compile(r"focusnav\] step \((-?\d+),(-?\d+)\) from #(-?\d+) -> #(-?\d+)")
cand_re = re.compile(r"focusnav\]\s+#(\d+) center=\((-?\d+),(-?\d+)\) rect=\[(-?\d+),(-?\d+);(-?\d+),(-?\d+)\]\s*(\S+)")

last_step = None
cands = []
for ln in lines:
    m = step_re.search(ln)
    if m:
        last_step = m
        cands = []  # reset; collect the block that follows
        continue
    if last_step is not None:
        c = cand_re.search(ln)
        if c:
            idx = int(c.group(1))
            cx, cy = int(c.group(2)), int(c.group(3))
            rect = [int(c.group(i)) for i in range(4, 8)]
            typ = c.group(8)
            header = (typ == "tabcontrol")
            cands.append({"i": idx, "center": (cx, cy), "rect": rect, "type": typ, "header": header})

assert cands, "no candidate block parsed"
cur = int(last_step.group(4))
print(f"parsed {len(cands)} candidates; last step ({last_step.group(1)},{last_step.group(2)}) #{last_step.group(3)} -> #{cur}")
for c in cands:
    print(f"  #{c['i']:2d} center={c['center']} rect={c['rect']} {c['type']} header={c['header']}")

# --- replica ---
def next_focus(cands, cur_idx, dx, dy):
    vertical = dy != 0
    sign = dy if vertical else dx
    skip_headers = not vertical
    cur = cands[cur_idx]
    cx, cy = cur["center"]
    cur_lo = cur["rect"][0] if vertical else cur["rect"][1]
    cur_hi = cur["rect"][2] if vertical else cur["rect"][3]
    # Tier 1: aligned (cross-axis band overlap), nearest primary, tie -> smaller cross-center
    best, best_p, best_cc = -1, 0, 0
    for i, c in enumerate(cands):
        ccx, ccy = c["center"]
        dp = (ccy - cy) if vertical else (ccx - cx)
        if dp * sign <= 0:
            continue
        if skip_headers and c["header"]:
            continue
        lo = c["rect"][0] if vertical else c["rect"][1]
        hi = c["rect"][2] if vertical else c["rect"][3]
        if hi <= cur_lo or lo >= cur_hi:
            continue
        pd = dp * sign
        cc = abs(ccx - cx) if vertical else abs(ccy - cy)
        if best < 0 or pd < best_p or (pd == best_p and cc < best_cc):
            best, best_p, best_cc = i, pd, cc
    if best >= 0:
        return best
    # Tier 2: half-plane nearest, score = |primary| + 2*|cross|
    best, best_score = -1, 0
    for i, c in enumerate(cands):
        ccx, ccy = c["center"]
        dp = (ccy - cy) if vertical else (ccx - cx)
        if dp * sign <= 0:
            continue
        if skip_headers and c["header"]:
            continue
        dc = abs(ccx - cx) if vertical else abs(ccy - cy)
        score = abs(dp) + 2 * dc
        if best < 0 or score < best_score:
            best, best_score = i, score
    return best

DIRS = {"RIGHT": (1, 0), "LEFT": (-1, 0), "DOWN": (0, 1), "UP": (0, -1)}

# --- validate replica against the observed last step (run24: #10 RIGHT -> #11) ---
if len(cands) > 11 and last_step and int(last_step.group(3)) == 10 and int(last_step.group(4)) == 11:
	v = next_focus(cands, 10, *DIRS["RIGHT"])
	print(f"\nreplica check: from #10 RIGHT -> #{v} (observed #11) {'OK' if v == 11 else 'MISMATCH'}")

# --- BFS from cur to target ---
assert any(c["i"] == TARGET for c in cands), f"target #{TARGET} not in candidates"
prev = {cur: None}
q = deque([cur])
while q:
    u = q.popleft()
    if u == TARGET:
        break
    for name, (dx, dy) in DIRS.items():
        v = next_focus(cands, u, dx, dy)
        if v >= 0 and v not in prev:
            prev[v] = (u, name)
            q.append(v)

if TARGET not in prev:
    print(f"\nNO PATH from #{cur} to #{TARGET}")
    sys.exit(1)

path = []
n = TARGET
while prev[n] is not None:
    u, name = prev[n]
    path.append(name)
    n = u
path.reverse()
print(f"\nROUTE #{cur} -> #{TARGET}: {' -> '.join(path)}  ({len(path)} presses)")