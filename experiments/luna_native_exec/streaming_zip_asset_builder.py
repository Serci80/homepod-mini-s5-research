#!/usr/bin/env python3
"""Build Xcode-style streaming zip byte stream (no central dir) for InstallCoordination asset."""
from __future__ import annotations

import io
from pathlib import Path

from pymobiledevice3.services.streaming_zip_conduit import (
    _CENTRAL_DIRECTORY_SIGNATURE,
    _app_directory_entries,
    _with_metadata,
)


def build_streaming_zip_for_app(app_dir: Path) -> bytes:
    entries = _with_metadata(_app_directory_entries(app_dir))
    buf = io.BytesIO()
    for entry in entries:
        buf.write(entry.header())
        for chunk in entry.chunks():
            buf.write(chunk)
    buf.write(_CENTRAL_DIRECTORY_SIGNATURE)
    return buf.getvalue()


if __name__ == "__main__":
    import sys

    app = Path(sys.argv[1])
    data = build_streaming_zip_for_app(app)
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else app.parent / f"{app.name}.streamingzip"
    out.write_bytes(data)
    print(out, len(data))