"""Refresh the matching garments, body and hand banks built with villagers.py --wardrobe."""
import sys,pickle
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parent))
import garment_install
import resident_groom_install
resident_groom_install.install()
resident_groom_install.install(hands=True)
tools=Path(__file__).resolve().parent
parcel=pickle.loads((tools/'baked/parcel.bin').read_bytes())
folds=pickle.loads((tools.parent/'ArtSource/PeopleFinish/parcel_robe.bin').read_bytes())
resident_groom_install.replace_section(1,'Hands_Young',parcel['Hands_Young'],carrier=True)
resident_groom_install.replace_section(1,'Retouched_Cloth',folds,carrier=True)
