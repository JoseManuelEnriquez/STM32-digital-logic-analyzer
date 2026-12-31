from pathlib import Path

from SCons.Script import Import

Import("env")

try:
    toolchain_dir = Path(
        env.PioPlatform().get_package_dir("toolchain-gccmingw32"))
except Exception:
    toolchain_dir = None

if toolchain_dir is not None:
    bin_dir = toolchain_dir / "bin"
    if bin_dir.is_dir():
        env.PrependENVPath("PATH", str(bin_dir))
