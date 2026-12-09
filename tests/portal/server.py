"""Private fake portal. No real D-Bus name or user session is contacted."""
import os
import sys
from pathlib import Path
import dbus
import dbus.service
import dbus.mainloop.glib
from gi.repository import GLib

assert os.environ.get("AUI_PRIVATE_BUS")=="yes"
dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus=dbus.SessionBus()
name=dbus.service.BusName("org.freedesktop.portal.Desktop",bus=bus,do_not_queue=True)
interface="org.freedesktop.portal.Request"
directory=Path(sys.argv[1])
objects={}
class Request(dbus.service.Object):
    def __init__(self,path,sender):
        super().__init__(bus,path)
        self.sender=sender
        self.path=path
        objects[path]=self

    def emit(self,code=0,uri=True):
        msg=dbus.lowlevel.SignalMessage(self.path,interface,"Response")
        msg.set_destination(self.sender)
        result={"ignored":dbus.UInt32(4,variant_level=1)}
        if uri:result["uris"]=dbus.Array(["file:///tmp/茶%20绘/资料"],signature="s",variant_level=1)
        msg.append(dbus.UInt32(code),result,signature='ua{sv}')
        bus.send_message(msg)
        return False

    @dbus.service.method(interface,in_signature='',out_signature='')
    def Close(self):
        (directory/'closed').write_text(self.path)
        self.emit()

class Desktop(dbus.service.Object):
    def request(self,parent,title,opts,sender,file):
        if title in ("选择输出目录","选择源目录"):
            assert parent.startswith("wayland:") and len(parent)>8 and file
            (directory/'parent_verified').write_text(str(title))
        else:
            assert parent in ("","wayland:~parent-你好","x11:12aB")
        token=str(opts['handle_token'])
        assert token.startswith("aui") and len(token)==19
        if file:assert bool(opts.get('directory',False))==(title in ('打开目录','选择输出目录','选择源目录'))
        else:assert title=='https://example.invalid/中文'
        path='/org/freedesktop/portal/desktop/request/'+sender[1:].replace('.','_')+'/'+token
        if title in ('legacy','legacy-early'):path+='_different'
        req=Request(path,sender)
        if title in ('early','legacy-early'):req.emit()
        elif title=='hold':(directory/'held').write_text(path)
        elif title=='vanish':GLib.timeout_add(40,loop.quit)
        elif title=='later':
            GLib.timeout_add(5,req.emit)
            GLib.timeout_add(10,req.emit,1)
        else:GLib.timeout_add(10,req.emit,{'cancel':1,'error':2}.get(title,0),file and title!='empty')
        return dbus.ObjectPath(path)

    @dbus.service.method('org.freedesktop.portal.FileChooser',in_signature='ssa{sv}',out_signature='o',sender_keyword='sender')
    def OpenFile(self,parent,title,opts,sender=None):
        return self.request(parent,title,opts,sender,True)

    @dbus.service.method('org.freedesktop.portal.OpenURI',in_signature='ssa{sv}',out_signature='o',sender_keyword='sender')
    def OpenURI(self,parent,uri,opts,sender=None):
        return self.request(parent,uri,opts,sender,False)
desktop=Desktop(bus,'/org/freedesktop/portal/desktop')
loop=GLib.MainLoop()
(directory/'ready').touch()
loop.run()
