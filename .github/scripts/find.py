import re
h=open("g.html",encoding="utf-8",errors="ignore").read()
print("len",len(h))
links=set(re.findall(r"https://cloud\.mail\.ru/public/[^\"'<> ]+",h))
print("CLOUDLINKS",len(links))
for l in sorted(links)[:40]: print(l)
for m in re.finditer(r"Server 2019",h):
    print("CTX",re.sub(r"\s+"," ",h[max(0,m.start()-300):m.start()+500])[:800])
