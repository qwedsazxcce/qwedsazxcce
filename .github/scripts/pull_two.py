import json,os,subprocess,sys,hashlib,urllib.parse
wl,f1,f2=sys.argv[1],sys.argv[2],sys.argv[3]
e1=sys.argv[4].strip().upper() if len(sys.argv)>4 else ""
e2=sys.argv[5].strip().upper() if len(sys.argv)>5 else ""
folder=json.load(open("f.json",encoding="utf-8"))["body"]
base=json.load(open("d.json",encoding="utf-8"))["body"]["weblink_get"][0]["url"].rstrip("/")
for name,exp in [(f1,e1),(f2,e2)]:
    f=next((x for x in folder["list"] if x["name"]==name),None)
    if not f:
        print("NOT_FOUND",name); sys.exit(1)
    print("TARGET",f["name"],f["size"],flush=True)
    url=base+"/"+urllib.parse.quote(f["weblink"],safe="/")
    print("URL",url,flush=True)
    r=subprocess.run(["curl","-L","--fail","--retry","6","--retry-all-errors","--retry-delay","5","--connect-timeout","30","-o",name,url,"-w","speed=%{speed_download} bytes=%{size_download}\\n"])
    if r.returncode!=0: print("CURL_FAIL",name); sys.exit(1)
    if os.path.getsize(name)!=f["size"]:
        print("SIZE_MISMATCH",name,os.path.getsize(name),f["size"]); sys.exit(1)
    h1=hashlib.sha1(open(name,"rb").read()).hexdigest().upper()
    h256=hashlib.sha256(open(name,"rb").read()).hexdigest()
    print("CHECK",name,"size_ok True sha1",h1,"sha256",h256,flush=True)
    if exp and h1!=exp:
        print("SHA1_MISMATCH",name,exp); sys.exit(1)
print("ALL_OK")
