import json,urllib.parse,subprocess,sys
folder=json.load(open("f.json",encoding="utf-8"))["body"]
base=json.load(open("d.json",encoding="utf-8"))["body"]["weblink_get"][0]["url"].rstrip("/")
if len(sys.argv)>1:
    wl=sys.argv[1]
else:
    isos=[f for f in folder["list"] if f["name"].lower().endswith(".iso")]
    pref=[f for f in isos if f["name"].startswith("en_") and "x64" in f["name"].lower()] or isos
    if not pref:
        print("NO_PROBE_FILE"); sys.exit(0)
    wl=pref[0]["weblink"]
print("BASE",base)
url=base+"/"+urllib.parse.quote(wl,safe="/")
print("URL",url)
r=subprocess.run(["curl","-sL","-m","20","-A","Mozilla/5.0","-r","0-1","-D","-","-o","/dev/null",url],capture_output=True,text=True).stdout
print("\n".join([x for x in r.splitlines() if x.lower().startswith(("http/","content-range","content-length"))])[:500])
