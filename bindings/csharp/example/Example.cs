using AuiLib;
using System;
using System.Text;
using System.Runtime.InteropServices;

class Example {
    static unsafe void Main() {
        var canvas = new Canvas(32, 24, 0xff101820);
        var rect = new AuiRect { x = 3, y = 4, w = 25, h = 15 };
        canvas.Round(rect, 6, 0xff36d9ba);
        uint hash = 2166136261;
        foreach (uint pixel in canvas.Pixels)
            hash = unchecked((hash ^ pixel) * 16777619);
        byte* buffer = stackalloc byte[64];
        AuiEdit editor = new AuiEdit();
        fixed (byte* text = Encoding.UTF8.GetBytes("茶🙂\0")) {
            if (Native.aui_edit_init(&editor, buffer, 64) == 0 ||
                Native.aui_edit_insert(&editor, text) == 0) throw new Exception("insert");
        }
        Native.aui_edit_key(&editor, Native.AUI_EDIT_BACKSPACE, 0);
        if (Encoding.UTF8.GetString(buffer, editor.length) != "茶" ||
            Native.aui_focus_next(1UL << 63, -1, 0) != 63) throw new Exception("ABI");
        AuiHandler handler = (data, id, msg) => msg->type == Native.AUI_DOWN ? 1 : 0;
        AuiNode node = new AuiNode { rect = rect, handler = Marshal.GetFunctionPointerForDelegate(handler) };
        AuiRoute route = new AuiRoute();
        AuiMessage down = new AuiMessage { type = Native.AUI_DOWN, x = 5, y = 6 };
        if (Native.aui_dispatch(&route, &node, 1, &down) != 1) throw new Exception("callback");
        GC.KeepAlive(handler);
        Console.WriteLine(hash.ToString("x8"));
    }
}
