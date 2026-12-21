"""Refresh only the five idle hand banks and the runner's free hand."""
import sys, pickle
from pathlib import Path

tools = Path(__file__).resolve().parent
sys.path.insert(0, str(tools))
import resident_groom_install as groom

groom.install(hands=True, indices=(0,1,2,4,5))
runner = pickle.loads((tools/'baked/parcel.bin').read_bytes())
groom.replace_section(1,'Hands_Young',runner['Hands_Young'],carrier=True)
