import json,os,subprocess,sys,hashlib,urllib.parse
wl,target=sys.argv[1],sys.argv[2]
expect=sys.argv[3].strip().lower() if len(sys.argv)>3 else ""
folder=json.load(open("f.json",encoding="utf-8"))["body"]
base=json.load(open("d.json",encoding="utf-8"))["body"]["weblink_get"][0]["url"].rstrip("/")
f=next((x for x in folder["list"] if x["name"]==target),None)
if not f:
    print("NOT_FOUND",target); print([x["name"] for x in folder["list"]][:5]); sys.exit(1)
print("TARGET",f["name"],f["size"],flush=True)
url=base+"/"+urllib.parse.quote(f["weblink"],safe="/")
print("URL",url,flush=True)
r=subprocess.run(["curl","-L","--fail","--retry","6","--retry-all-errors","--retry-delay","5","--connect-timeout","30","-o",target,url,"-w","speed=%{speed_download} bytes=%{size_download}\\n"])
if r.returncode!=0: print("CURL_FAIL"); sys.exit(1)
sz=os.path.getsize(target)
if sz!=f["size"]:
    print("SIZE_MISMATCH",sz,f["size"]); sys.exit(1)
h1=hashlib.sha1(open(target,"rb").read()).hexdigest().upper()
h256=hashlib.sha256(open(target,"rb").read()).hexdigest()
print("CHECK size_ok True sha1",h1,"sha256",h256,flush=True)
if expect:
    print("EXPECT_SHA256",expect,"match",h256==expect)
    if h256!=expect: sys.exit(1)
print("ALL_OK")
