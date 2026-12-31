"""Convert an emulator-only Vince 1080x2160 BGRX capture."""
from PIL import Image
from pathlib import Path
import sys
frame = Image.frombytes('RGB', (1080,2160), Path(sys.argv[1]).read_bytes(), 'raw','BGRX')
frame.save(sys.argv[2])
