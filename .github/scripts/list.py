import json,sys
d=json.load(open("f.json",encoding="utf-8"))["body"]
print("FOLDER",d["name"],d["size"],len(d["list"]))
for f in d["list"]:
    print("F|%s|%d|%s" % (f.get("name"),f.get("size",0),f.get("weblink")))
