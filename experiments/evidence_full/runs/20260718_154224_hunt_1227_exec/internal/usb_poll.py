import subprocess,re,time,sys
path=sys.argv[1]
last=None
open(path,"a").close()
while True:
    out=subprocess.check_output(["ioreg","-p","IOUSB","-l","-w0"],text=True,errors="replace")
    pid="none"
    for b in re.split(r"\+-o\s+", out):
        m=re.search(r'"idVendor"\s*=\s*(\d+)',b)
        if not m or int(m.group(1))!=0x05AC: continue
        pid="0x%04X"%int(re.search(r'"idProduct"\s*=\s*(\d+)',b).group(1))
        break
    if pid!=last:
        import datetime
        line=f"{datetime.datetime.utcnow().strftime('%Y-%m-%dT%H:%M:%SZ')} {last} -> {pid}"
        print(line, flush=True)
        open(path,"a").write(line+"\n")
        if pid=="0x1227":
            open(path+".dfu","a").write(line+"\n")
        last=pid
    time.sleep(0.05)
