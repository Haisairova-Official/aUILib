"""Generate standalone FFI declarations for the little-endian 64-bit aUILib ABI.
Only parse the declaration subset used by our headers. Fail on unknown types
or a mismatch with the build's export catalogue. No runtime dependencies.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "bindings"
sys.path.insert(0, str(ROOT))
from tools.modules import definitions, exports
from tools.platforms import ADAPTERS, symbols

types = {
    # (Python, Rust, C#, Java, LuaJIT, size)
    "int": ("c_int", "i32", "int", "int", "int", 4),
    "uint32_t": ("c_uint32", "u32", "uint", "int", "uint32_t", 4),
    "uint64_t": ("c_uint64", "u64", "ulong", "long", "uint64_t", 8),
    "void": ("None", "()", "void", "void", "void", 0),
    "ptr": ("c_void_p", "*mut c_void", "IntPtr", "MemorySegment", "void *", 8),
    "char": ("c_char", "c_char", "byte", "byte", "char", 1),
    "AuiHandler": ("AuiHandler", "AuiHandler", "IntPtr", "MemorySegment", "AuiHandler", 8),
}
for alias, target in {"unsigned":"uint32_t","Window":"uint64_t","HWND":"ptr","BOOL":"int"}.items():
    types[alias] = types[target]
structs, constants, functions = {}, {}, {}
alignments = {}

def typename(t, lang):
    if t.endswith("*"):
        if lang == 5: return 8
        base = t.removeprefix("const ").rstrip("*").strip()
        if base in ("void","Display","Visual") or base.startswith("struct wl_"):
            return types["ptr"][lang]
        if t == "const char*" and lang == 0:
            return "c_char_p"
        v = types[base][lang]
        return (f"POINTER({v})", ("*const " if t.startswith("const ") else "*mut ")+v,
                v+"*", "MemorySegment", t, 8)[lang]
    return types[t][lang]

def parse_arg(arg):
    arg = re.sub(r"\s*\*\s*", "* ", arg.strip())
    arg = re.sub(r"\w+\[4\]$", "*", arg).strip()
    m = re.fullmatch(r"((?:const )?(?:struct wl_\w+|\w+)(?:\s*\*)?)(?:\s+\w+)?", arg)
    if not m:
        raise ValueError(arg)
    return m[1].replace(" *","*")

def parse(path):
    text = re.sub(r"/\*.*?\*/", "", path.read_text(), flags=re.S)
    text = re.sub(r'^\s*(?:#.*|extern "C" \{|\})\s*$', '', text, flags=re.M)
    text = ' '.join(text.split())
    for enum in re.findall(r"enum \{([^}]+)\}",text):
        val=0
        for item in enum.split(","):
            key, _, number = item.strip().partition("=")
            if number: val=int(number)
            constants[key.strip()]=val
            val+=1
    for body,name in re.findall(r"typedef struct \{([^}]+)\} (Aui\w+);",text):
        size,alignment,fields=0,1,[]
        for decl in body.strip().rstrip(";").split(";"):
            base,items = re.fullmatch(r"((?:const )?(?:struct wl_\w+|\w+)) (.*)",decl.strip()).groups()
            for item in items.split(","):
                item=item.strip()
                t=base+("*" if item.startswith("*") else "")
                n=typename(t,5)
                align=alignments.get(t,n)
                size=(size+align-1)//align*align
                fields.append((item.lstrip("*"),t,size))
                size+=n
                alignment=max(alignment,align)
        size=(size+alignment-1)//alignment*alignment
        structs[name]=(fields,size,alignment)
        types[name]=(name,)*5+(size,)
        alignments[name]=alignment
    for ret,func,params in re.findall(r"((?:const )?\w+\s*\*?)\s*(aui_\w+)\(([^)]*)\);",text):
        ret=ret.strip().replace(" *","*")
        functions[func]=(ret,[] if params=="void" else [parse_arg(a) for a in params.split(",")])

for h in ("aui","aui_edit","aui_widgets","aui_route","aui_native","aui_wayland","aui_x11","aui_win32",
          "aui_actions","aui_touch","aui_transaction","aui_geometry","aui_field","aui_history","aui_flex","aui_virtual","aui_multiedit","aui_pango_geometry","aui_damage","aui_frame","aui_wait","aui_wlgroup","aui_decoration","aui_android","aui_android_ime","aui_android_label","aui_ios",
          "aui_portal","aui_atspi","aui_android_picker","aui_android_access","aui_ios_picker","aui_ios_access"):
    parse(ROOT/"include"/(h+".h"))
expected=set(exports(definitions())+symbols(ADAPTERS))
if set(functions)!=expected:
    raise ValueError(set(functions)^expected)

def emit(name, lines):
    dest=OUT/name
    text="\n".join(lines)+"\n"
    if "--check" in sys.argv:
        if not dest.exists() or dest.read_text()!=text:
            raise SystemExit("Stale binding: "+name)
    else:
        dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_text(text)

warning="Generated from include/ by tools/bindings.py. Edit headers, then regenerate."
py=["# "+warning, "from ctypes import (CDLL, Structure, CFUNCTYPE, POINTER, sizeof, c_char, c_char_p,",
    "                    c_uint32, c_uint64, c_int, c_void_p)", "import os", "import sys", "",
    'if sizeof(c_void_p) != 8 or sys.byteorder != "little": raise ImportError("aUILib requires a little-endian 64-bit process")',""]
rs=["// "+warning, "use core::ffi::{c_char, c_void};",""]
cs=["// "+warning,"using System;", "using System.Runtime.InteropServices;", "namespace AuiLib {"]
lua=["-- "+warning,'local ffi = require("ffi")','assert(ffi.abi("64bit") and ffi.abi("le"), "aUILib requires a little-endian 64-bit process")','ffi.cdef[[']
java=["// "+warning,"package auilib;","import java.lang.foreign.*;", "import java.lang.invoke.MethodHandle;",
      "import java.nio.file.Path;", "import java.util.concurrent.ConcurrentHashMap;",
      "import static java.lang.foreign.ValueLayout.*;", "public final class Aui {",
      '    static { if (ADDRESS.byteSize() != 8 || java.nio.ByteOrder.nativeOrder() != java.nio.ByteOrder.LITTLE_ENDIAN)',
      '        throw new UnsupportedOperationException("aUILib requires a little-endian 64-bit process"); }',
      "    private final SymbolLookup lib;",
      "    private final ConcurrentHashMap<String,MethodHandle> handles = new ConcurrentHashMap<>();",
      "    public Aui(Path file, Arena arena) { lib = SymbolLookup.libraryLookup(file.toAbsolutePath(), arena); }",
      "    public boolean has(String name) { return lib.find(name).isPresent(); }",
      "    private MethodHandle bind(String name, FunctionDescriptor fd) {",
      "        return handles.computeIfAbsent(name, n -> Linker.nativeLinker().downcallHandle(",
      "            lib.find(n).orElseThrow(() -> new UnsatisfiedLinkError(n)), fd));",
      "    }",
      "    public static final FunctionDescriptor HANDLER = FunctionDescriptor.of(JAVA_INT,ADDRESS,JAVA_INT,ADDRESS);"]
for name,(fields,size,alignment) in structs.items():
    py += ["",f"class {name}(Structure):","    _fields_ = ["]
    rs += ["#[repr(C)]","#[derive(Copy, Clone)]",f"pub struct {name} {{"]
    cs += ["[StructLayout(LayoutKind.Sequential)]",f"public unsafe struct {name} {{"]
    lua += ["typedef struct {"]
    java += [f"    public static final class {name} {{",
             f"        public static final int SIZE={size}, ALIGN={alignment};",
             "        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }"]
    for field,t,offset in fields:
        py.append(f'        ("{field}", {typename(t,0)}),')
        rs.append(f'    pub {"r#" if field=="type" else ""}{field}: {typename(t,1)},')
        cs.append(f"    public {typename(t,2)} {field};")
        lua.append(f"    {typename(t,4)} {field};")
        java.append(f"        public static final long {field} = {offset}L;")
    py += ["    ]",f"assert sizeof({name}) == {size}"]
    rs += ["}",f"const _: [(); {size}] = [(); core::mem::size_of::<{name}>()];",""]
    cs += ["}"]
    lua += ["} "+name+";"]
    java += ["    }"]
    if name=="AuiMessage":
        py.append("AuiHandler = CFUNCTYPE(c_int, c_void_p, c_int, POINTER(AuiMessage))")
        rs.append('pub type AuiHandler = Option<unsafe extern "C" fn(*mut c_void, i32, *const AuiMessage) -> i32>;')
        cs += ["[UnmanagedFunctionPointer(CallingConvention.Cdecl)]",
               "public unsafe delegate int AuiHandler(IntPtr data, int id, AuiMessage* message);"]
        lua.append("typedef int (*AuiHandler)(void*,int,const AuiMessage*);")

cs += ["public static unsafe class Native {",
       '    static Native() { if (IntPtr.Size != 8 || !BitConverter.IsLittleEndian)',
       '        throw new PlatformNotSupportedException("aUILib requires a little-endian 64-bit process"); }']
lua += ["enum {"]
for k,v in constants.items():
    py.append(f"{k} = {v}")
    rs.append(f"pub const {k}: i32 = {v};")
    cs.append(f"    public const int {k} = {v};")
    lua.append(f"    {k} = {v},")
    java.append(f"    public static final int {k} = {v};")
lua += ["};"]
py += ["","SIGNATURES = {"]
rs += ['','#[link(name = "aui")]', 'unsafe extern "C" {']
for name,(ret,params) in functions.items():
    def args(i):
        return ", ".join(f"{typename(t,i)} p{n}" for n,t in enumerate(params))
    py.append(f'    "{name}": ({typename(ret,0)}, [{", ".join(typename(t,0) for t in params)}]),')
    ra=", ".join(f"p{i}: {typename(t,1)}" for i,t in enumerate(params))
    rs.append(f"    pub fn {name}({ra})"+(";" if ret=="void" else f" -> {typename(ret,1)};"))
    cs += ['    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]',
           f"    public static extern {typename(ret,2)} {name}({args(2)});"]
    lua.append(f'{typename(ret,4)} {name}({args(4) or "void"});')
    jret=typename(ret,3)
    layouts={"int":"JAVA_INT","long":"JAVA_LONG","MemorySegment":"ADDRESS"}
    jd=", ".join(layouts[typename(t,3)] for t in ([ret] if ret!="void" else [])+params)
    desc="ofVoid" if ret=="void" else "of"
    jargs=", ".join("p"+str(i) for i in range(len(params)))
    prefix="" if ret=="void" else "return ("+jret+") "
    java += [f"    public {jret} {name}({args(3)}) throws Throwable {{",
             f'        {prefix}bind("{name}", FunctionDescriptor.{desc}({jd})).invokeExact({jargs});',"    }"]
py += ["}",'''
def load(path=None):
    """Load a full or pruned binary. Missing exports stay absent."""
    path = path or os.getenv("AUILIB_PATH") or ("aui.dll" if os.name == "nt" else "libaui.so")
    lib = CDLL(os.fspath(path))
    for name, (ret, args) in SIGNATURES.items():
        fn = getattr(lib, name, None)
        if fn is not None:
            fn.restype, fn.argtypes = ret, args
    return lib''']
rs += ["}"]
cs += ["}","}"]
lua += ["]]",'return { C = ffi.C, load = function(path) return ffi.load(path or os.getenv("AUILIB_PATH") or "aui") end }']
java += ["}"]
for path,lines in [("python/auilib/raw.py",py),("rust/src/sys.rs",rs),("csharp/Aui.cs",cs),
                   ("java/auilib/Aui.java",java),("luajit/aui.lua",lua)]:
    emit(path, lines)
print(f"{len(functions)} functions, {len(structs)} structures, {len(constants)} constants")
