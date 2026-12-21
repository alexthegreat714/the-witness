"""CPU checks for offline staging. No Unreal imports, files, or remote calls."""
import json
from pathlib import Path
from types import SimpleNamespace as Obj
import unittest
from unittest.mock import Mock

import market_metahumans as market


def fixtures():
    # Position proxies from the installed gizmo bounds in native Y-up,
    # reordered into the Z-up layout the subsystem exposes to Python.
    model = Path('D:/Games/Epic Games/UE_5.9')/market.PLUGIN/'Content/Face/IdentityTemplate/bounds_config.json'
    if model.is_file():
        return [tuple((row[0][i]+row[1][i])*.5 for i in (0,2,1))
                for row in json.loads(model.read_text())]
    return [(x,y,z) for x in (-7,-5,0,5,7) for z in range(136,158,3) for y in (5,)]


def body():
    return [Obj(name=name,min_measurement=lo,max_measurement=hi,is_active=False)
            for name,lo,hi in [('Height',150,200),('Across Shoulder',32,50),
            ('Waist',58,104),('Muscularity',-1,1),('Hip',65,130),('Forearm',21,37)]]


class MarketCastTests(unittest.TestCase):
    def test_layout(self):
        market.validate_cast()
        keys = {market.identity(r,mode)[0] for mode in ('Skin','Geometry','Groom') for r in market.CAST}
        self.assertEqual(len(keys),15)
        self.assertIn('MHC_Miriam_Geometry_e2148154aa',keys)
        self.assertIn('MHC_Clerk_Skin_b4e6b0c351',keys)
        self.assertTrue(market.inventory(Path('missing_engine'))['missing'])

    def test_grooms(self):
        heads = set()
        hair = set()
        for role in market.CAST:
            preset,items = market.dressing(role)
            heads.add(preset)
            hair.add(items['Hair'])
            self.assertNotIn('WI_DefaultGarment',str(items))
            self.assertTrue({'Hair','Eyebrows','Eyelashes','Peachfuzz'}<=items.keys())
            self.assertEqual('Beard' in items,role.name in ('Salter','Cook'))
            loaded = {path:Obj(name=path.split('/')[-1]) for path in items.values()}
            keys = []
            def add(slot_name,wardrobe_item):
                return Obj(to_asset_name_string=lambda:wardrobe_item.name,
                           references_same_asset=lambda value:value.to_asset_name_string()==wardrobe_item.name)
            def select(selection):
                keys.append(Obj(selection=selection))
                return True
            preview = Obj(try_add_item_from_wardrobe_item=add,
                          default_instance=Obj(try_add_slot_selection=select,
                                               get_slot_selection_data=lambda:keys))
            u = Obj(load_asset=loaded.__getitem__,MetaHumanWardrobeItem=Obj,MetaHumanPipelineSlotSelection=Obj)
            api = Obj(get_preview_collection=lambda a:preview,
                      on_edit_preview_collection=lambda a:setattr(a,'internal_collection',preview))
            asset = Obj()
            market.apply_wardrobe(u,api,asset,role)
            self.assertEqual(set(market.selections(asset,role)),set(items))
            keys.pop()
            with self.assertRaises(RuntimeError):
                market.selections(asset,role)
        self.assertEqual(len(heads),5)
        self.assertEqual(len(hair),5)

    def test_deltas(self):
        points = fixtures()
        adjustments = []
        for role in market.CAST:
            updates = market.sculpt(points,role)
            self.assertTrue(all(abs(v)<.25 for d in updates.values() for v in d))
            adjustments.append(tuple(updates.items()))
            constraints = body()
            targets = market.fit(constraints,role)
            self.assertEqual(targets['height'],role.height)
            self.assertFalse(constraints[-1].is_active)
        self.assertEqual(len(set(adjustments)),5)
        with self.assertRaises(ValueError):
            market.sculpt([(0.,0.,0.)]*25,market.CAST[0])

    def test_create_readback(self):
        # Model the asset/metadata contract and scope cleanup. An unimplemented
        # call, including auto-rig or texture download, fails this double.
        vector = lambda x,y,z: Obj(x=x,y=y,z=z)
        rows = {}
        def create(asset_name,package_path,asset_class,factory):
            path = package_path+'/'+asset_name
            self.assertNotIn(path,rows)
            rows[path] = asset_class(tags={},get_path_name=lambda:path+'.'+asset_name,
                                    eyes_settings=Obj(eye_left=Obj(),eye_right=Obj()),
                                    points=[vector(*xyz) for xyz in fixtures()])
            return rows[path]
        def translate(character,landmark_indices,deltas):
            for i,d in zip(landmark_indices,deltas):
                p = character.points[i]
                p.x += d.x
                p.y += d.y
                p.z += d.z
        sub = Obj(try_add_object_to_edit=lambda asset:True,
                  is_object_added_for_editing=lambda asset:True,remove_object_to_edit=Mock(),
                  get_body_constraints=lambda asset:body(),set_body_constraints=Mock(),
                  commit_body_state=Mock(),get_face_landmarks=lambda character:character.points,
                  translate_face_landmarks=translate,commit_face_state=Mock(),
                  commit_skin_settings=Mock(),commit_eyes_settings=Mock())
        lib = Obj(does_asset_exist=rows.__contains__,get_metadata_tag=lambda a,k:a.tags.get(k),
                  set_metadata_tag=lambda a,k,v:a.tags.update({k:v}),save_loaded_asset=Mock(return_value=True))
        u = Obj(MetaHumanCharacter=Obj,MetaHumanCharacterFactoryNew=Obj,
                MetaHumanCharacterEditorSubsystem=Obj,get_editor_subsystem=lambda cls:sub,
                load_asset=rows.__getitem__,EditorAssetLibrary=lib,Vector=vector,
                AssetToolsHelpers=Obj(get_asset_tools=lambda:Obj(create_asset=create)),
                new_object=lambda type:type(),MetaHumanCharacterEyeIrisProperties=Obj,
                MetaHumanCharacterSkinSettings=Obj,MetaHumanCharacterSkinProperties=Obj,
                MetaHumanCharacterFrecklesProperties=Obj,MetaHumanCharacterFrecklesMask=Obj(TYPE2=2),
                MetaHumanCharacterSkinPreviewMaterial=Obj(EDITABLE=1),log=lambda s:None)
        with self.assertRaises(FileNotFoundError):
            market.stage(u,'Geometry',False)
        for mode in ('Geometry','Skin'):
            market.stage(u,mode,True)
            market.stage(u,mode,True)
            market.stage(u,mode,False)
        self.assertEqual(len(rows),10)
        self.assertEqual(lib.save_loaded_asset.call_count,10)
        self.assertEqual(sub.commit_skin_settings.call_count,5)
        self.assertEqual(sub.remove_object_to_edit.call_count,10)
        first = next(iter(rows.values()))
        first.tags.clear()
        with self.assertRaises(RuntimeError):
            market.stage(u,'Geometry',True)
        self.assertFalse(first.tags)
        sub.commit_body_state.side_effect = RuntimeError('simulated edit failure')
        with self.assertRaises(RuntimeError):
            market.edit(u,sub,first,market.CAST[0],'Geometry')
        self.assertEqual(sub.remove_object_to_edit.call_count,11)


if __name__=='__main__':
    unittest.main()
