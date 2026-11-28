import re,json
h=open("g.html",encoding="utf-8",errors="ignore").read()
print("len",len(h))
links=set(re.findall(r"https://cloud\.mail\.ru/public/[^\"'<> ]+",h))
print("CLOUDLINKS",len(links))
for l in sorted(links):
    if "?" not in l: print("CLOUD",l)
def obj_after(key):
    i=h.find('"'+key+'"')
    if i<0: return None
    j=h.find("{",i)
    if j<0: return None
    depth=0; instr=False; esc=False
    for k in range(j,len(h)):
        c=h[k]
        if instr:
            if esc: esc=False
            elif c=="\\": esc=True
            elif c=='"': instr=False
        else:
            if c=='"': instr=True
            elif c=="{": depth+=1
            elif c=="}":
                depth-=1
                if depth==0: return h[j:k+1]
    return None
raw=obj_after("serverSideFolders")
if raw:
    try:
        d=json.loads(raw.replace("\\/","/"))
        cnt=d.get("count") or {}
        print("FOLDER_NAME",d.get("name"))
        print("FOLDER_WEBLINK",d.get("weblink"))
        print("FOLDER_SIZE",d.get("size"),"FILES",cnt.get("files"),"FOLDERS",cnt.get("folders"))
    except Exception as e:
        print("PARSE_ERR",e)
else:
    print("NO_SERVER_SIDE_FOLDERS")
