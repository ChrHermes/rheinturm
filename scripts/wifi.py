"""Provision the named Wi-Fi partition after flashing the verified ESP32-S3 or ESP32."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib


def encode(source):
    values = {}
    for line in source.splitlines():
        key, sep, value = line.partition("=")
        key = key.strip()
        if not sep or key.startswith("#"):
            continue
        value = value.strip()
        if value.startswith(("'", '"')):
            if len(value) < 2 or value[-1] != value[0]:
                raise ValueError("Unclosed quote in .env")
            value = value[1:-1]
        values[key] = value.encode()

    data = b"RTW1"
    for prefix in ("PRIMARY", "SECONDARY"):
        ssid = values.get(prefix + "_WIFI_SSID", b"")
        password = values.get(prefix + "_WIFI_PASS", b"")
        if not 1 <= len(ssid) <= 32 or b"\0" in ssid:
            raise ValueError(prefix + "_WIFI_SSID requires 1–32 bytes")
        if not 8 <= len(password) <= 63 or b"\0" in password:
            raise ValueError(prefix + "_WIFI_PASS requires 8–63 bytes")
        data += struct.pack("32s64s", ssid, password)
    return data + struct.pack("<I", zlib.crc32(data))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="omit for validation only")
    args = parser.parse_args()
    try:
        payload = encode(Path(__file__).resolve().parents[1].joinpath(".env").read_text())
    except ValueError as error:
        sys.exit(str(error))
    if args.port:
        tool = Path(os.environ["IDF_PATH"]) / "components/partition_table/parttool.py"
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "wifi.bin"
            image.write_bytes(payload)
            subprocess.run([sys.executable, str(tool), "--port", args.port,
                            "write_partition", "--partition-name", "wifi_pair",
                            "--input", str(image)], check=True)
    else:
        print("Both Wi-Fi profiles valid")
