using System;
using System.IO;
using AuiLib;

class Form {
    static unsafe int Main(string[] args) {
        // Mono probes the assembly directory for DllImport("aui").
        if (!File.Exists(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "libaui.so")))
            return 2;

        var form = new AuiFlex {
            bounds = new AuiRect { x = 10, y = 20, w = 300, h = 72 },
            gap = 8, line_gap = 8, wrap = 1
        };
        var field = new AuiFlexItem { minimum = 80, natural = 180, grow = 1, cross = 32 };
        var browse = new AuiFlexItem { minimum = 64, natural = 80, cross = 32 };
        var items = new[] { field, browse, field, browse };
        int lines;
        fixed (AuiFlexItem* ptr = items)
            lines = Native.aui_flex(&form, ptr, items.Length);
        var log = new AuiVirtualList();
        var rows = new AuiVirtualSource {
            first_id = 1, count = 100000, row_height = 20, height = 105, delta = 65
        };
        int fetch = Native.aui_virtual_list(&log, &rows);
        Console.Write(lines);
        foreach (var item in items) {
            var r = item.rect;
            Console.Write(" {0} {1} {2} {3}", r.x, r.y, r.w, r.h);
        }
        Console.WriteLine(" {0} {1} {2} {3} {4} {5}", fetch, log.first, log.last,
                          log.visible_first, log.visible_last, log.first_y);
        if (args.Length == 1 && args[0] == "--hold") {
            Console.Out.Flush();
            Console.ReadLine();
        }
        return 0;
    }
}
