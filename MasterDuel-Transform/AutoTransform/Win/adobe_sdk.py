"""Prepare private Windows build dependencies without committing Adobe SDK files."""
import argparse
import base64
import hashlib
import io
import os
from pathlib import Path
import subprocess
import tarfile
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[3]
AE = "AfterEffectsSDK_26.5_win"
PR = "Premiere Pro 26.0 C++ SDK"
REQUIRED = {
    f"{AE}/Examples/Resources/PiPLtool.exe",
    f"{AE}/Examples/Headers/AE_Effect.h",
    f"{PR}/Examples/Headers/PrSDKGPUDeviceSuite.h",
    f"{PR}/Examples/Projects/GPUVideoFilter/Utils/PrGPUFilterModule.h",
    *(f"{AE}/Examples/Util/{name}" for name in (
        "AEFX_SuiteHelper.c", "AEGP_SuiteHandler.cpp", "MissingSuiteError.cpp", "Smart_Utils.cpp"
    )),
}
# Leave room below both the GitHub secret and Windows per-variable limits.
CHUNK = 30000
PARTS = 24
PREFIX = "MD_WIN_SDK_"


def pack():
    buffer = io.BytesIO()
    with tarfile.open(fileobj=buffer, mode="w:xz") as tar:
        for folder, filename in [(AE, AE + ".zip"), (PR, PR + " Windows.zip")]:
            with zipfile.ZipFile(ROOT / "local_sdk" / filename) as source:
                for name in sorted(source.namelist()):
                    if not name.startswith(folder + "/Examples/"):
                        continue
                    path = name.split("/Examples/", 1)[1]
                    headers = ("Headers/", "Util/") if folder == AE else ("Headers/",)
                    if name not in REQUIRED and not (path.startswith(headers) and path.endswith((".h", ".hpp"))):
                        continue
                    data = source.read(name)
                    info = tarfile.TarInfo(name)
                    info.size = len(data)
                    tar.addfile(info, io.BytesIO(data))
    payload = buffer.getvalue()
    encoded = base64.b64encode(payload).decode("ascii")
    if len(encoded) > CHUNK * PARTS:
        raise ValueError("SDK is too large for the configured secret slots")
    size = (len(encoded) + PARTS - 1) // PARTS
    result = {f"{PREFIX}{i:02}": encoded[i*size:(i+1)*size] for i in range(PARTS)}
    result[PREFIX + "SHA256"] = hashlib.sha256(payload).hexdigest()
    return {key: value for key, value in result.items() if value}


def restore(values, destination):
    encoded = "".join(values.get(f"{PREFIX}{i:02}", "") for i in range(PARTS))
    data = base64.b64decode(encoded, validate=True)
    if not data or hashlib.sha256(data).hexdigest() != values.get(PREFIX + "SHA256"):
        raise ValueError("Missing or incomplete Windows SDK secrets in windows-build")
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:xz") as tar:
        if not REQUIRED.issubset(tar.getnames()):
            raise ValueError("Missing SDK build files")
        tar.extractall(destination, filter="data")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["check", "upload", "restore"])
    args = parser.parse_args()
    if args.command == "restore":
        restore(os.environ, ROOT / "local_sdk")
    else:
        secrets = pack()
        with tempfile.TemporaryDirectory() as temp:
            restore(secrets, temp)
        print(f"Verified SDK archive ({len(secrets)-1} parts)", flush=True)
        if args.command == "upload":
            for name, value in secrets.items():
                subprocess.run(["gh", "secret", "set", name, "--repo", "Chamhyul/Masterduel-Transform",
                                "--env", "windows-build"], input=value.encode("ascii"), check=True)
