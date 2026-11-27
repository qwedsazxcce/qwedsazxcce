import json,urllib.parse,subprocess,sys
d=json.load(open("d.json"))["body"]
base=d["weblink_get"][0]["url"]
print("BASE",base)
wl=sys.argv[1] if len(sys.argv)>1 else "Jqy6/qLysFcJbF/en_windows_11_enterprise_ltsc_2024_with_update_26100.9974_aio_4in1_x64_v26.11.13_by_adguard.iso"
url=base.rstrip("/")+"/"+urllib.parse.quote(wl,safe="/")
print("URL",url)
r=subprocess.run(["curl","-sI","-m","20","-A","Mozilla/5.0","-r","0-1",url],capture_output=True,text=True).stdout
print(r[:500])
