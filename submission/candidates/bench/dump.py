import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))
import run_submission_tests as r
jobs = r.reference_cases(sys.argv[1], sys.argv[2], 60)
with open("cases.txt","w") as f:
    f.write(f"{len(jobs)}\n")
    for name,count,walls,packages,row in jobs:
        f.write(f"{name} {len(packages)} {row['total_moves']} {row['total_turns']}\n")
        f.write(" ".join(f"{x} {y}" for x,y in packages)+"\n")
        for y in range(16):
            for x in range(16):
                n,e,s,w = walls[(x,y)]
                f.write(str(n*1+e*2+s*4+w*8)+" ")
        f.write("\n")
print(len(jobs))
