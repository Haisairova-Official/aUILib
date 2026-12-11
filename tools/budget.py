"""Enforce the decimal release limit on linked libraries and applications."""
import argparse
from pathlib import Path

RELEASE_LIMIT = 100_000


def enforce_release_budget(actual, requested=None):
    """Return the limit, or fail before publishing an oversized runtime file."""
    limit = RELEASE_LIMIT if requested is None else requested
    if not 1 <= limit <= RELEASE_LIMIT:
        raise ValueError(f"release budget must be between 1 and {RELEASE_LIMIT} bytes")
    if actual > limit:
        raise SystemExit(f"{actual} bytes exceeds {limit} byte budget.")
    return limit


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", type=Path, nargs="+", help="files shipped together; sizes are summed")
    args = parser.parse_args()
    total = sum(path.stat().st_size for path in args.files)
    enforce_release_budget(total)
    print(f"Release: {total:,} / {RELEASE_LIMIT:,} bytes")
