local ffi = require("ffi")
local bit = require("bit")
local a = require("aui")
local lib = a.load()
local pixels = ffi.new("uint32_t[?]", 32 * 24)
for i = 0, 767 do pixels[i] = 0xff101820 end
local s = ffi.new("AuiSurface", {pixels, 32, 24, 32})
local rect = ffi.new("AuiRect", {3, 4, 25, 15})
lib.aui_round(s, rect, 6, 0xff36d9ba)
local hash = 2166136261
for i = 0, 767 do
    local x = bit.bxor(hash, pixels[i])
    hash = bit.tobit(x * 403 + bit.lshift(x, 24))
end
local buffer = ffi.new("char[64]")
local e = ffi.new("AuiEdit")
assert(lib.aui_edit_init(e, buffer, 64) == 1)
assert(lib.aui_edit_insert(e, "茶🙂") == 1)
lib.aui_edit_key(e, a.C.AUI_EDIT_BACKSPACE, 0)
assert(ffi.string(buffer) == "茶")
assert(lib.aui_focus_next(0x8000000000000000ULL, -1, 0) == 63)
print(bit.tohex(hash))
