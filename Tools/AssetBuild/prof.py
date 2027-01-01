import sys,re
shot=sys.argv[1]; on=False; r=[]
for l in open(sys.argv[2],errors="ignore"):
    if "BOT profile "+shot in l: on=True; continue
    if on and ("BOT" in l): break
    if on and "┃" in l:
        c=l.split("┃"); 
        if len(c)<4: continue
        x=re.findall(r"([\d.]+) ms",c[1]); i=re.findall(r"([\d.]+) ms",c[2])
        if x and i: r.append((float(i[0]),float(x[0]),c[3].rstrip()))
for i,x,n in r:
    if i>.45: print(f"{i:6.2f} {x:6.2f} {n[:90]}")
