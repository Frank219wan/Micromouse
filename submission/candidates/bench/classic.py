import os, random, sys
d = sys.argv[1] if len(sys.argv) > 1 else "mazefiles/classic"
files = sorted(f for f in os.listdir(d) if f.endswith(".txt"))
out = []
rng = random.Random(2026)
for f in files:
    L = open(os.path.join(d,f), errors="replace").read().splitlines()
    L = [l for l in L if l.strip()]
    if len(L) < 33 or len(L[0].rstrip()) < 65: continue
    def ch(r,c):
        return L[r][c] if c < len(L[r]) else ' '
    walls = {}
    ok = True
    for y in range(16):
        for x in range(16):
            r = 2*(15-y)+1
            n = ch(r-1,4*x+2) == '-'
            s = ch(r+1,4*x+2) == '-'
            w = ch(r,4*x) == '|'
            e = ch(r,4*x+4) == '|'
            walls[(x,y)] = [n,e,s,w]
    # reachable
    seen = {(0,0)}; st=[(0,0)]
    D=[(0,1),(1,0),(0,-1),(-1,0)]
    while st:
        x,y = st.pop()
        for k,(dx,dy) in enumerate(D):
            nx,ny=x+dx,y+dy
            if 0<=nx<16 and 0<=ny<16 and not walls[(x,y)][k] and not walls[(nx,ny)][(k+2)%4] and (nx,ny) not in seen:
                seen.add((nx,ny)); st.append((nx,ny))
    if (15,15) not in seen: continue
    cells = sorted(seen - {(0,0),(15,15)})
    for count in (2,4,6,8,10):
        pk = rng.sample(cells, count)
        out.append((f[:-4], pk, walls))
with open("classic_cases.txt","w") as fh:
    fh.write(f"{len(out)}\n")
    for name,pk,walls in out:
        fh.write(f"{name} {len(pk)} 0 0\n")
        fh.write(" ".join(f"{x} {y}" for x,y in pk)+"\n")
        fh.write(" ".join(str(sum(b<<i for i,b in enumerate(walls[(x,y)]))) for y in range(16) for x in range(16))+"\n")
print(len(out), "cases from", len(out)//5, "mazes")
