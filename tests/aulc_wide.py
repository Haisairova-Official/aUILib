"""Drive the expanded Aulc panels on an isolated niri output at scale 2."""

import argparse
import json
import re
import shutil
import time
from pathlib import Path

from aulc import ID, service, session, wait_for
from PIL import Image


def exercise(program, xvfb, out):
    out.mkdir(mode=0o700, parents=True, exist_ok=True)
    with (
        session(xvfb, prefer_no_csd=True) as (env, msg, keys),
        service(out, env, [program, "--trace"], lambda p: p) as app,
    ):

        def trace():
            return (out / (program.name + ".log")).read_text()

        def window():
            return next(
                (
                    w
                    for w in json.loads(msg("-j", "windows"))
                    if w["pid"] == app.pid and w["app_id"] == ID and w["is_focused"]
                ),
                None,
            )

        w = wait_for(window, app)
        assert w["is_floating"] and w["title"] == "Aulc", w
        ident = str(w["id"])

        def geometry(width, mark=0):
            def matches():
                focused = window()
                if not focused or focused["layout"]["window_size"] != [width, 580]:
                    return False
                frames = re.findall(
                    r"^FRAME w=(\d+) h=(\d+).*controls=(\d+)",
                    trace()[mark:],
                    re.MULTILINE,
                )
                return frames and frames[-1] == (str(width * 2), "1160", "3")

            wait_for(matches, app)

        def resize(width):
            mark = len(trace())
            msg("action", "set-window-width", "--id", ident, str(width))
            geometry(width, mark)
            msg(
                "action",
                "move-floating-window",
                "--id",
                ident,
                "--x",
                "20",
                "--y",
                "10",
            )
            wait_for(
                lambda: window()["layout"]["tile_pos_in_workspace_view"] == [20, 10],
                app,
            )

        def expect(value, *events, base=None, bits=None):
            mark = len(trace())
            keys(*events)

            def ok():
                displays = re.findall(r"^DISPLAY (.+)$", trace()[mark:], re.MULTILINE)
                expected = f"[{value}]"
                if base is not None:
                    expected += f" base={base} bits={bits}"
                return displays and displays[-1] == expected

            try:
                wait_for(ok, app)
            except TimeoutError as e:
                raise AssertionError((value, events, trace()[mark:][-500:])) from e

        def click(x, y):
            return f"at:{2 * (20 + x)},{2 * (10 + y)}", "down", "up"

        def capture(name):
            # Move off the keys and mode controls to discard hover. Preserve
            # the exact compositor PNG, including all three caption buttons.
            keys("at:900,220")
            time.sleep(0.35)
            path = out / (name + ".png")
            path.unlink(missing_ok=True)
            msg(
                "action",
                "screenshot-window",
                "--id",
                ident,
                "--show-pointer",
                "false",
                "--path",
                str(path),
            )
            wait_for(
                lambda: (
                    path.is_file() and path.read_bytes().endswith(b"IEND\xaeB\x60\x82")
                ),
                app,
            )
            with Image.open(path) as image:
                assert image.size == (1520, 1160), image.size
                image.verify()

        geometry(388)
        expect("30", "3", "0")
        resize(760)
        keys("F2")
        expect("0.5", *click(60, 206))
        capture("science")
        print("30 from narrow keypad → sin(30°) = 0.5", flush=True)
        keys("F3")
        expect("65535", "Escape", *"65535", base=10, bits=64)
        expect("FFFF", *click(60, 190), base=16, bits=64)
        capture("programmer")
        expect("65535", *click(60, 228), base=10, bits=64)
        expect("177777", *click(60, 265), base=8, bits=64)
        expect("1111111111111111", *click(60, 302), base=2, bits=64)
        expect("FFFF", *click(60, 190), base=16, bits=64)
        print("DEC, HEX, OCT and BIN agree", flush=True)
        # Dropped high bits must stay cleared when the word grows again.
        for x, bits in [(53, 8), (115, 16), (175, 32)]:
            expect("FF", *click(x, 124), base=16, bits=bits)
        expect("DEADBEEF", "Escape", *"deadbeef", base=16, bits=32)
        capture("programmer-hex")
        resize(388)
        expect("0.5", "Return")
        resize(760)
        expect("3735928559", *click(60, 228), base=10, bits=32)
        expect("DEADBEEF", "F6", "F6", "F6", base=16, bits=32)
        keys(*click(335, 24))
        expect("1", *click(450, 445))
        keys(*click(425, 24))
        expect("DEADBEEF", *click(237, 124), base=16, bits=64)
        expect("EF", *click(53, 124), base=16, bits=8)
        print(
            "8/16/32/64-bit mask, F6, mode switch, collapse and restore passed",
            flush=True,
        )
        keys(*click(736, 24))
        assert app.wait(timeout=5) == 0
        print(f"PASS expanded panels and close. Original PNGs in {out}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--program", type=Path, required=True)
    parser.add_argument("--xvfb", type=Path, default=shutil.which("Xvfb"))
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if not args.xvfb:
        parser.error("provide --xvfb PATH")
    exercise(
        args.program.resolve(strict=True),
        args.xvfb.resolve(strict=True),
        args.out.resolve(),
    )


if __name__ == "__main__":
    main()
