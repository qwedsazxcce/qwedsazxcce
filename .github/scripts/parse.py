import json,sys
h=open(sys.argv[1],encoding="utf-8",errors="ignore").read()
m=h.find("window.cloudSettings =")
print("marker",m)
if m<0:
    print(h[:800]); raise SystemExit
s=h[m+len("window.cloudSettings ="):]
e=s.find(";</script>")
raw=s[:e].strip().replace("\\/","/")
d=json.loads(raw)
print("keys",list(d.keys()))
print("dispatcher",d.get("dispatcher",{}).get("weblink_get"))
print("request",{k:v for k,v in d.get("request",{}).items() if k in ("weblink","folder","sort")})
def walk(o,p=""):
    if isinstance(o,dict):
        if "name" in o and "weblink" in o: print("FILE",o.get("name"),o.get("size"),o.get("weblink"),o.get("type"))
        for k,v in o.items(): walk(v,p+"/"+k)
    elif isinstance(o,list):
        for i,v in enumerate(o[:200]): walk(v,p+"[%d]"%i)
walk(d)
