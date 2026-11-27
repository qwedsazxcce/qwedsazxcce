import json,os,subprocess,sys,hashlib,urllib.parse
wl=sys.argv[1]
EXP={"en_":"0F13691F34EAAB16CAC63DB7B92FCA65A00CEF30","cn_":"5EE4EF3BC9B8E430BA28438F4C6C1E500EE9169A"}
folder=json.load(open("f.json",encoding="utf-8"))["body"]
base=json.load(open("d.json",encoding="utf-8"))["body"]["weblink_get"][0]["url"].rstrip("/")
picks=[f for f in folder["list"] if (f["name"].startswith("en_") and f["name"].endswith(".iso")) or (f["name"].startswith("cn_") and f["name"].endswith(".exe"))]
print("PICKS",[(p["name"],p["size"]) for p in picks],flush=True)
for f in picks:
    url=base+"/"+urllib.parse.quote(f["weblink"],safe="/")
    print("GET",url,flush=True)
    r=subprocess.run(["curl","-L","--fail","--retry","6","--retry-all-errors","--retry-delay","5","--connect-timeout","30","-o",f["name"],url,"-w","speed=%{speed_download} bytes=%{size_download}\\n"])
    if r.returncode!=0: print("CURL_FAIL",f["name"]); sys.exit(1)
    sz=os.path.getsize(f["name"])
    if sz!=f["size"]:
        print("SIZE_MISMATCH",sz,f["size"]); sys.exit(1)
    exp=EXP.get(f["name"][:3])
    h1=hashlib.sha1(open(f["name"],"rb").read()).hexdigest().upper()
    h256=hashlib.sha256(open(f["name"],"rb").read()).hexdigest().upper()
    print("CHECK",f["name"],"size_ok",sz==f["size"],"sha1",h1,"exp",exp,"sha1_ok",h1==exp,"sha256",h256,flush=True)
    if h1!=exp: sys.exit(1)
print("ALL_OK")
