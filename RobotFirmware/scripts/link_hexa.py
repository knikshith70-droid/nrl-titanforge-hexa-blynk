# New linker integration for unmodified NRL SDK archives. No whole-archive:
# the competition runner and self-registering OpModes are not application entry points.
Import("env")
from pathlib import Path
root = Path(env["PROJECT_DIR"]) / "lib"
names = ("HexaNRL", "HexaServos", "HexaOLED", "HexaLED", "HexaPower")
archives = [root / n / "lib" / "xtensa-esp32s3" / ("lib" + n + "_static.a") for n in names]
for archive in archives:
    if not archive.is_file():
        raise RuntimeError("Missing original HEXA archive: " + str(archive))
    env.Append(LIBPATH=[str(archive.parent)], LIBS=[archive.stem[3:]])
env.Depends(str(Path(env.subst("$BUILD_DIR")) / "firmware.elf"), [str(a) for a in archives])
