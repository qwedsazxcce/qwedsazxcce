import re,sys
h=open("s.html",encoding="utf-8",errors="ignore").read()
print("len",len(h))
t=re.search(r"<title>(.*?)</title>",h,re.S)
print("TITLE",t.group(1)[:120] if t else None)
for l in sorted(set(re.findall(r"https://files\.rg-adguard\.net/file/[^\"'<> ]+",h)))[:25]: print("FILE",l)
for l in sorted(set(re.findall(r"https://cloud\.mail\.ru/public/[^\"'<> ]+",h)))[:25]: print("CLOUD",l)
for m in re.finditer(r"Server 2019",h):
    print("CTX",re.sub(r"\s+"," ",h[max(0,m.start()-200):m.start()+400])[:600])
