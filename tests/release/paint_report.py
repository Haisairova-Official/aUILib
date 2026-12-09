"""Validate the paired TeaGFX runs produced by docs/p15-paint.md."""

import argparse
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()

    def load(name):
        return json.loads((args.root / name).read_text())

    pixels = load("pixels/pixels.json")
    assert pixels["checked"] >= 370 and pixels["scales"] == [120, 210, 240]
    assert [run["frames"] for run in pixels["scroll"]] == [60, 240]
    hashes = {}
    for run in pixels["scroll"]:
        count = run["frames"]
        assert run["buffer_switches"] == count - 1
        assert 0 < run["repair_pixels"] < run["full_pixels"]
        reference = None
        for profile, label in (("preview", "全绘"), ("frame", "局部")):
            folder = f"{profile}-{count}"
            info = load(f"{folder}/desktop.json")
            trace = load(f"{folder}/scroll-us.json")
            if reference is None:
                reference = trace["positions"]
            assert trace["positions"] == reference
            assert hashes.setdefault(profile, info["sha256"]) == info["sha256"]
            if count == 60:
                idle = info["idle"]
                assert idle["seconds"] >= 60
                assert idle["runs"] == idle["wire_bytes"] == idle["cpu_ns"] == 0
            scroll = info["scroll"]
            assert scroll["axis_events"] == scroll["commits"] == count
            assert scroll["buffer_switches"] == count - 1
            assert scroll["surface_pixels"] == run["full_pixels"]
            assert len(trace["dirty_pixels"]) == count
            area = scroll["submitted_pixels"]
            if profile == "preview":
                assert area == run["full_pixels"]
            else:
                assert 0 < area <= run["repair_pixels"]
                assert len(set(trace["dirty_pixels"])) == 1
            cpu = info["scroll_cpu"]["ns"] / 1_000_000
            rss = info["rss"]["VmHWM"]
            heap = info["heap"]
            print(
                f"| {count} | {label} | {cpu:.2f} | "
                f"{scroll['p50_us']:g} / {scroll['p95_us']} | {rss:,} | "
                f"{heap['peak_requested_bytes']:,} | {heap['allocations']:,} |"
            )
    assert hashes["preview"] != hashes["frame"]


if __name__ == "__main__":
    main()
