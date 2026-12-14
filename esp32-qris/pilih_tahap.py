"""Select exactly one complete firmware version; call from the project root."""
from pathlib import Path
import shutil
import sys

root = Path(__file__).resolve().parent
versions = {p.name[:2]: p for p in (root/'versi').glob('*.cpp')}
versions['uji-logika'] = root/'tests/firmware_logic.cpp'
key = sys.argv[1].zfill(2) if len(sys.argv) == 2 else ''
if key not in versions:
    raise SystemExit('Pilih 1 sampai 5, atau uji-logika: python pilih_tahap.py 1')
(root/'src').mkdir(exist_ok=True)
shutil.copyfile(versions[key], root/'src/main.cpp')
print(versions[key].name + ' -> src/main.cpp. Lanjutkan PlatformIO: Build.')
