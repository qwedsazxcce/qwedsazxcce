import json,os,subprocess,sys,hashlib,urllib.parse
wl=sys.argv[1]
folder=json.load(open("f.json",encoding="utf-8"))["body"]
base=json.load(open("d.json",encoding="utf-8"))["body"]["weblink_get"][0]["url"].rstrip("/")
picks=[f for f in folder["list"] if (f["name"].startswith("en_") and f["name"].endswith(".iso")) or (f["name"].startswith("cn_") and f["name"].endswith(".exe"))]
print("PICKS",[(p["name"],p["size"]) for p in picks])
for f in picks:
    url=base+"/"+urllib.parse.quote(f["weblink"],safe="/")
    print("GET",url,flush=True)
    r=subprocess.run(["curl","-L","--fail","--retry","6","--retry-all-errors","--retry-delay","5","--connect-timeout","30","-o",f["name"],url,"-w","speed=%{speed_download} bytes=%{size_download}\\n"])
    if r.returncode!=0: print("CURL_FAIL",f["name"]); sys.exit(1)
    sz=os.path.getsize(f["name"])
    ok = sz==f["size"]
    h=hashlib.sha1(open(f["name"],"rb").read()).hexdigest().upper()
    print("CHECK",f["name"],sz,"/",f["size"],"size_ok",ok,"sha1_ok",h==f.get("hash"),h,flush=True)
    if not ok or h!=f.get("hash"): sys.exit(1)
print("ALL_OK")
