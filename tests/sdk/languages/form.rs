// Build against the SDK's auilib crate. See check.py for the static link flags.
use auilib::sys::*;
use std::io::{self, Write};

fn main() {
    let form = AuiFlex {
        bounds: AuiRect {
            x: 10,
            y: 20,
            w: 300,
            h: 72,
        },
        gap: 8,
        line_gap: 8,
        vertical: 0,
        wrap: 1,
    };
    // Both zeroed structures contain only integers, including the output rect.
    let field = AuiFlexItem {
        minimum: 80,
        natural: 180,
        grow: 1,
        cross: 32,
        ..unsafe { std::mem::zeroed() }
    };
    let browse = AuiFlexItem {
        minimum: 64,
        natural: 80,
        grow: 0,
        ..field
    };
    let mut items = [field, browse, field, browse];
    let mut log: AuiVirtualList = unsafe { std::mem::zeroed() };
    let rows = AuiVirtualSource {
        ids: std::ptr::null(),
        first_id: 1,
        count: 100000,
        row_height: 20,
        height: 105,
        delta: 65,
    };
    // All objects live through the calls. A null ids selects consecutive IDs.
    let lines = unsafe { aui_flex(&form, items.as_mut_ptr(), items.len() as i32) };
    let fetch = unsafe { aui_virtual_list(&mut log, &rows) };
    print!("{lines}");
    for item in items {
        let r = item.rect;
        print!(" {} {} {} {}", r.x, r.y, r.w, r.h);
    }
    println!(
        " {} {} {} {} {} {}",
        fetch, log.first, log.last, log.visible_first, log.visible_last, log.first_y
    );
    if std::env::args().nth(1).as_deref() == Some("--hold") {
        io::stdout().flush().unwrap();
        io::stdin().read_line(&mut String::new()).unwrap();
    }
}
