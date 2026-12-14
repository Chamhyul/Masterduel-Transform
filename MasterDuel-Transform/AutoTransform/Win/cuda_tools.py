"""Install only the CUDA components required to compile the plugin on a hosted runner."""
import hashlib
import os
from pathlib import Path
import shutil
import tempfile
import urllib.request
import zipfile

# NVIDIA redistrib_12.9.1.json, windows-x86_64. No display driver or GPU required.
PACKAGES = {
    "cuda_cccl": ("12.9.27", "17aaa7c6b8f94a417d8f3261780b7e34b9cbdfab7513bce86768623b06aa28b5"),
    "cuda_cudart": ("12.9.79", "179e9c43b0735ffe67207b3da556eb5a0c50f3047961882b7657d3b822d34ef8"),
    "cuda_nvcc": ("12.9.86", "227b109663b5e57d2718bcabb24a4ba0d9d4e52d958e327dc476f7c28691be85"),
    "cuda_opencl": ("12.9.19", "7c78e05697a3f74510c4154b175ce4597ed0719c7793236ca7f3989eccae0ff6"),
}


def install(root):
    for name, (version, digest) in PACKAGES.items():
        archive = f"{name}-windows-x86_64-{version}-archive"
        url = f"https://developer.download.nvidia.com/compute/cuda/redist/{name}/windows-x86_64/{archive}.zip"
        print(f"Installing {name} {version}", flush=True)
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "component.zip"
            with urllib.request.urlopen(url, timeout=120) as response, path.open("wb") as out:
                shutil.copyfileobj(response, out)
            with path.open("rb") as source:
                if hashlib.file_digest(source, "sha256").hexdigest() != digest:
                    raise ValueError(f"Checksum mismatch for {name}")
            with zipfile.ZipFile(path) as package:
                package.extractall(work)
            shutil.copytree(Path(work) / archive, root, dirs_exist_ok=True)
    for file in ("bin/nvcc.exe", "include/cuda_runtime.h", "include/CL/cl.h",
                 "lib/x64/cudart_static.lib", "lib/x64/OpenCL.lib"):
        if not (root / file).is_file():
            raise FileNotFoundError(file)


if __name__ == "__main__":
    install(Path(os.environ["CUDA_PATH"]))
