use auilib::{sys::*, Canvas, Editor};
fn main() {
    let mut canvas = Canvas::new(32, 24, 0xff101820);
    canvas.round(
        AuiRect {
            x: 3,
            y: 4,
            w: 25,
            h: 15,
        },
        6,
        0xff36d9ba,
    );
    let hash = canvas
        .pixels()
        .iter()
        .fold(2166136261u32, |h, p| (h ^ p).wrapping_mul(16777619));
    let mut editor = Editor::new(64);
    assert!(editor.insert("茶🙂"));
    editor.key(AUI_EDIT_BACKSPACE, false);
    assert_eq!(editor.text(), "茶");
    assert_eq!(unsafe { aui_focus_next(1u64 << 63, -1, 0) }, 63);
    println!("{hash:08x}");
}
