import sys
for fn in sys.argv[1:]:
    rows=[l.split() for l in open(fn)]
    ok=[r for r in rows if r[4]=='1']
    m=sum(int(r[5]) for r in ok)/len(ok); t=sum(int(r[6]) for r in ok)/len(ok)
    print(f"{fn}: complete {len(ok)}/{len(rows)} mean moves {m:.1f} mean turns {t:.1f}", end="")
    if rows[0][2]!='0':
        match=sum(1 for r in rows if r[5]==r[2] and r[6]==r[3])
        print(f"  match-ref {match}/{len(rows)}",end="")
    print()
