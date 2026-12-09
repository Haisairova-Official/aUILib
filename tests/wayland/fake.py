#!/usr/bin/python3
import os,sys,json,time
a=sys.argv[1:];name=os.path.basename(sys.argv[0]);case=os.environ["TCASE"]
n=name=="niri"
def fail(msg):
    with open("build/waytest/fail.log","a") as f:print(msg,file=f)
    sys.exit(31)
if a==(["msg","--json","windows"] if n else ["-j","clients"]):
    if case=="timeout":time.sleep(1.8)
    if case=="close":
        os.close(1)
        time.sleep(1.8)
    if case=="flood":
        try: print('x'*1300000)
        except BrokenPipeError:pass
        sys.exit(0)
    pid=os.getppid()
    target="io.azklib.aUILib"
    key="app_id" if n else "class"
    tk="id" if n else "address"
    owner={tk:18446744073709551615 if n else "0xABCDEF","title":'injected, } "pid":123 \\ "class": "io.azklib.aUILib"',"workspace":{"id":42,"class":"io.azklib.aUILib","pid":pid},"pid":pid,key:target}
    other={tk:31415 if n else "0xf00d",key:target,"pid":pid+1,"is_focused":True}
    wrong={tk:3163 if n else '0x22',key:"io.azklib.Other","pid":pid}
    records=[other,owner,wrong]
    if case=='none':records=[other,wrong]
    if case=='ambiguous':records.append(owner)
    if case=='badid':owner[tk]='0xD00D" hi'
    if case=='null':owner['pid']=None
    if case=='nested':owner[key]="wrong"
    if case=='malformed':print(json.dumps(records)[:-1])
    elif case=='rawsecond':print(json.dumps(records)+' []')
    else: print(json.dumps(records,ensure_ascii=False,indent=2))
    sys.exit(0)
with open('build/waytest/dispatch.log','a') as f:print(json.dumps(a),file=f)
if n:
    if a!=['msg','action','toggle-window-floating','--id','18446744073709551615']:fail(a)
    sys.exit(0 if case!='error' else 1)
else:
    if a==['dispatch','hl.dsp.window.float({window="address:0xABCDEF",action="toggle"})']:
        print("Invalid dispatcher" if case=='legacy' else "Window not found" if case=='error' else "ok")
    elif case=='legacy' and a==['dispatch','togglefloating','address:0xABCDEF']:print('ok')
    else:fail(a)
