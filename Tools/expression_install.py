"""Refresh materials and grooms after face_detail_install.py in the Unreal commandlet."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import resident_install
import market_groom_install
market_groom_install.install()
