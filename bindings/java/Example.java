import auilib.Aui;
import java.lang.foreign.*;
import java.nio.file.Path;
import static java.lang.foreign.ValueLayout.*;

public final class Example {
    public static void main(String[] args) throws Throwable {
        try (var arena = Arena.ofConfined()) {
            var lib = new Aui(Path.of(args[0]), arena);
            var pixels = arena.allocate(JAVA_INT, 32 * 24);
            for (int i = 0; i < 768; i++) pixels.setAtIndex(JAVA_INT, i, 0xff101820);
            var s = Aui.AuiSurface.alloc(arena);
            s.set(ADDRESS, Aui.AuiSurface.pixels, pixels);
            s.set(JAVA_INT, Aui.AuiSurface.width, 32);
            s.set(JAVA_INT, Aui.AuiSurface.height, 24);
            s.set(JAVA_INT, Aui.AuiSurface.stride, 32);
            var rect = arena.allocateFrom(JAVA_INT, 3, 4, 25, 15);
            lib.aui_round(s, rect, 6, 0xff36d9ba);
            int hash = 0x811c9dc5;
            for (int i = 0; i < 768; i++)
                hash = (hash ^ pixels.getAtIndex(JAVA_INT, i)) * 16777619;
            var edit = Aui.AuiEdit.alloc(arena);
            var buffer = arena.allocate(64);
            if (lib.aui_edit_init(edit, buffer, 64) == 0 ||
                lib.aui_edit_insert(edit, arena.allocateFrom("茶🙂")) == 0)
                throw new AssertionError("insert");
            lib.aui_edit_key(edit, Aui.AUI_EDIT_BACKSPACE, 0);
            if (!buffer.getString(0).equals("茶") || lib.aui_focus_next(Long.MIN_VALUE,-1,0)!=63)
                throw new AssertionError("ABI");
            System.out.printf("%08x%n", hash);
        }
    }
}
