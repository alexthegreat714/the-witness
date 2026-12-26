"""Exercise the actual assembly commandlet script against in-memory Unreal doubles.

Run with python -B Tools/test_market_assembly.py. No editor, GPU, source
packages, sign-in, or online service are used. A new session reads only
the packages the previous session successfully saved.
"""
from copy import deepcopy
from pathlib import Path
import runpy
import sys
from types import SimpleNamespace as Obj
import unittest
from unittest.mock import patch

import market_metahumans as mh

SCRIPT = Path(__file__).with_name('market_assembly.py')
EPIC = '-WitnessEpicMarketRig'
ALL = '-WitnessAllMarketCast'
BUILD = '-WitnessBuildMarketCast'
NAMES = ['Miriam','Widow','Salter','Cook','Clerk']


def source(role):
    return mh.PACKAGE+'/'+mh.identity(role,'Groom')[0]


def copy_path(name):
    role = next(r for r in mh.CAST if r.name==name)
    digest = mh.identity(role,'Groom')[1]
    return mh.PACKAGE+'/Assemble/'+digest[:10]+'/'+name


def blueprint(name):
    return '/Game/MetaHumans/'+name+'/BP_'+name


class Item:
    def __init__(self,path):
        self.name = path.split('/')[-1]

    def to_asset_name_string(self):
        return self.name


class Parameter:
    def __init__(self,name):
        self.name = name
        self.level = None

    def set_float(self,value):
        self.level = value
        return True

    def get_float(self):
        return self.level


class Instance:
    def __init__(self,role):
        self.slots = {k:Item(v) for k,v in mh.dressing(role)[1].items()}
        self.values = {}

    def get_instance_parameters(self,item_path):
        values = [Parameter(n) for n in ('Melanin','Roughness','Whiteness')]
        self.values[item_path.item_key.name] = values
        return values

    def get_slot_selection_data(self):
        return [Obj(selection=Obj(slot_name=k,selected_item=v)) for k,v in self.slots.items()]


class Character:
    def __init__(self,role,index):
        self.path = source(role)
        self.tags = {'MarketIndex':str(index),'WitnessCast':mh.identity(role,'Groom')[1]}
        self.internal_collection = Obj(default_instance=Instance(role))
        eye = Obj(iris=Obj(primary_color_u=role.iris[0],primary_color_v=role.iris[1]))
        self.skin_settings = Obj(skin=Obj(show_top_underwear=True))
        self.eyes_settings = Obj(eye_left=eye,eye_right=deepcopy(eye))
        self.has_face_dna_blendshapes = False
        self.has_high_resolution_textures = False

    def get_path_name(self):
        return self.path+'.'+self.get_name()

    def get_name(self):
        return self.path.split('/')[-1]

    def get_editor_property(self,prop):
        return getattr(self,prop)


class Studio:
    """Expose only the offline contract needed by market_assembly.py."""
    def __init__(self):
        self.files = {source(r):Character(r,i) for i,r in enumerate(mh.CAST)}
        self.classes = {}
        self.calls = []
        self.active = None
        self.fail = None
        self.corrupt_duplicate = None
        self.project = mh.PROJECT.parent

    def unreal(self,flags):
        return Obj(
            EditorAssetLibrary=self,MetaHumanCharacter=Character,load_asset=self.load,
            MetaHumanPaletteItemPath=Obj,
            get_editor_subsystem=lambda cls:self,MetaHumanCharacterEditorSubsystem=Studio,
            SystemLibrary=Obj(get_command_line=lambda:' '.join(flags)),
            Paths=Obj(project_dir=lambda:self.project,convert_relative_path_to_full=str),
            MetaHumanCharacterAutoRiggingRequestParams=Obj,MetaHumanCharacterTextureRequestParams=Obj,
            MetaHumanRigType=Obj(JOINTS_AND_BLEND_SHAPES='full'),
            MetaHumanCharacterEditorBuildParameters=Obj,MetaHumanQualityLevel=Obj(HIGH='high'),
            MetaHumanDefaultPipelineType=Obj(OPTIMIZED='optimized'),log=lambda msg:None)

    def launch(self,*flags):
        previous = sys.path[:]
        try:
            with patch.dict(sys.modules,{'unreal':self.unreal(flags)}):
                runpy.run_path(str(SCRIPT),run_name='__main__')
        finally:
            sys.path[:] = previous
            if self.active is not None:
                raise AssertionError('Leaked edit session')

    def load(self,path):
        return deepcopy(self.files.get(path))

    def save_directory(self,path,dirty,recursive):
        return True

    def list_assets(self,path):
        return [f'{path}/Part{i}' for i in range(6)]

    def does_asset_exist(self,path):
        return path in self.files or path in self.classes

    def load_blueprint_class(self,path):
        return self.classes.get(path)

    def get_metadata_tag(self,asset,key):
        return asset.tags.get(key,'')

    def set_metadata_tag(self,asset,key,value):
        asset.tags[key] = value

    def duplicate_asset(self,src,dest):
        assert src in self.files and not self.does_asset_exist(dest)
        duplicate = self.load(src)
        duplicate.path = dest
        duplicate.tags = {}
        if self.corrupt_duplicate:
            self.corrupt_duplicate(duplicate)
        self.calls.append(('stage',duplicate.get_name()))
        return duplicate

    def save_loaded_asset(self,asset,only_if_dirty):
        assert (asset.path.startswith(mh.PACKAGE+'/Assemble/') or asset.path in self.classes) and not only_if_dirty
        self.calls.append(('save',asset.get_name()))
        if self.fail==self.calls[-1]:
            return False
        self.files[asset.path] = deepcopy(asset)
        return True

    def try_add_object_to_edit(self,asset):
        assert self.active is None and asset.path.startswith(mh.PACKAGE+'/Assemble/')
        self.calls.append(('open',asset.get_name()))
        if self.fail==self.calls[-1]:
            return False
        self.active = asset
        return True

    def is_object_added_for_editing(self,asset):
        return self.active is asset

    def remove_object_to_edit(self,asset):
        assert asset is self.active
        self.calls.append(('close',asset.get_name()))
        self.active = None

    def request_auto_rigging(self,asset,request):
        assert self.active is asset and request.blocking and not request.report_progress
        assert request.rig_type=='full' and not asset.has_face_dna_blendshapes
        self.calls.append(('rig',asset.get_name()))
        if self.fail==('login',asset.get_name()):
            raise RuntimeError('Epic sign-in failed')
        asset.has_face_dna_blendshapes = self.fail!=self.calls[-1]

    def request_texture_sources(self,asset,request):
        assert self.active is asset and request.blocking and not request.report_progress
        assert asset.has_face_dna_blendshapes and not asset.has_high_resolution_textures
        self.calls.append(('texture',asset.get_name()))
        asset.has_high_resolution_textures = self.fail!=self.calls[-1]

    def can_build_meta_human(self,asset,log_error):
        assert self.active is asset
        return (asset.has_face_dna_blendshapes and asset.has_high_resolution_textures
                and self.fail!=('ready',asset.get_name()))

    def commit_skin_settings(self,asset,settings):
        assert not settings.skin.show_top_underwear
        asset.skin_settings = settings

    def commit_eyes_settings(self,asset,eyes):
        assert asset is self.active
        asset.eyes_settings = eyes

    def assemble_for_preview(self,asset):
        self.preview = deepcopy(asset.internal_collection)

    def get_preview_collection(self,asset):
        return self.preview

    def on_edit_preview_collection(self,asset):
        asset.internal_collection = deepcopy(self.preview)

    def build_meta_human(self,character,params):
        name = character.get_name()
        assert self.can_build_meta_human(character,False) and blueprint(name) not in self.classes
        assert params.absolute_build_path=='/Game/MetaHumans'
        assert params.common_folder_path=='/Game/MetaHumans/Common'
        assert params.pipeline_type=='optimized' and params.pipeline_quality=='high'
        self.calls.append(('build',name))
        if self.fail!=self.calls[-1]:
            self.classes[blueprint(name)] = 'class'
            bp=deepcopy(character)
            bp.path=blueprint(name)
            bp.tags={}
            self.files[bp.path]=bp

    def operations(self):
        return [(op,name) for op,name in self.calls if op in ('stage','rig','texture','build')]


def bad_signature(a):
    a.tags['WitnessCast']='foreign'


def bad_index(a):
    a.tags['MarketIndex']='4'


def bad_iris(a):
    a.eyes_settings.eye_left.iris.primary_color_u=.97


def bad_hair(a):
    a.internal_collection.default_instance.slots['Hair']=Item('WI_Hair_S_Unknown')


class AssemblyTests(unittest.TestCase):
    def setUp(self):
        self.studio = Studio()

    def test_explicit_opt_in_and_default_scope(self):
        s = self.studio
        for args in [(),(ALL,),('--epic',),('-WitnessEpicMarketRig=0',),('-NotWitnessEpicMarketRig',)]:
            s.launch(*args)
            self.assertEqual(s.calls,[])
        with self.assertRaises(RuntimeError):
            s.launch(BUILD)
        self.assertEqual(s.calls,[])
        s.launch(EPIC)
        self.assertEqual(s.operations(),[('stage','Miriam'),('rig','Miriam'),('texture','Miriam')])
        self.assertFalse(s.classes)
        self.assertEqual(s.files[copy_path('Miriam')].tags,s.files[source(mh.CAST[0])].tags)
        self.assertFalse(s.files[source(mh.CAST[0])].has_face_dna_blendshapes)

    def test_reject_unknown_context(self):
        s = self.studio
        s.project = mh.PROJECT.parent.parent
        with self.assertRaises(RuntimeError):
            s.launch(EPIC)
        s.project = mh.PROJECT.parent
        with patch.object(mh,'CAST',mh.CAST[::-1]),self.assertRaises(RuntimeError):
            s.launch(EPIC,ALL)
        self.assertEqual(s.calls,[])

    def test_reject_missing_or_non_character(self):
        for replacement in (None,object()):
            s = Studio()
            s.files[source(mh.CAST[0])] = replacement
            with self.assertRaises(RuntimeError):
                s.launch(EPIC)
            self.assertEqual(s.calls,[])

    def test_reject_altered_source_or_staged_copy(self):
        for staged in (False,True):
            for corrupt in (bad_signature,bad_index,bad_iris,bad_hair):
                with self.subTest(staged=staged,damage=corrupt.__name__):
                    s = Studio()
                    if staged:
                        s.launch(EPIC)
                        s.calls.clear()
                    corrupt(s.files[copy_path('Miriam') if staged else source(mh.CAST[0])])
                    with self.assertRaises(RuntimeError):
                        s.launch(EPIC,BUILD)
                    self.assertEqual(s.calls,[])

    def test_assembled_palette_matches_portraits_and_preserves_working_copies(self):
        s = self.studio
        s.launch(EPIC,ALL)
        s.launch(BUILD,ALL)
        for role in mh.CAST:
            hue,value,melanin = mh.FINISH[role.name]
            staged = s.files[copy_path(role.name)]
            result = s.files[blueprint(role.name)]
            for eye in [result.eyes_settings.eye_left,result.eyes_settings.eye_right]:
                self.assertEqual((eye.iris.primary_color_u,eye.iris.primary_color_v),(hue,value))
            self.assertEqual(staged.eyes_settings.eye_left.iris.primary_color_v,role.iris[1])
            self.assertFalse(staged.internal_collection.default_instance.values)
            material = result.internal_collection.default_instance.values
            self.assertTrue(material)
            for params in material.values():
                self.assertEqual([p.level for p in params],[melanin,.43,0.])

    def test_reject_damaged_duplicate_before_request(self):
        for corrupt in (bad_iris,bad_hair):
            with self.subTest(damage=corrupt.__name__):
                s = Studio()
                s.corrupt_duplicate = corrupt
                with self.assertRaises(RuntimeError):
                    s.launch(EPIC)
                self.assertEqual(s.operations(),[('stage','Miriam')])

    def test_early_stop_on_sign_in_or_empty_response(self):
        for failure in ('login','rig'):
            with self.subTest(failure=failure):
                s = Studio()
                s.fail = (failure,'Miriam')
                with self.assertRaises(RuntimeError):
                    s.launch(EPIC,ALL,BUILD)
                self.assertEqual(s.operations(),[('stage','Miriam'),('rig','Miriam')])
                self.assertEqual(s.calls[-1],('close','Miriam'))
                self.assertFalse(s.files[copy_path('Miriam')].has_face_dna_blendshapes)

    def test_persist_completed_rig_and_resume_from_texture(self):
        s = self.studio
        s.fail = ('texture','Widow')
        with self.assertRaises(RuntimeError):
            s.launch(ALL,EPIC,BUILD)
        self.assertEqual(s.operations()[-1],('texture','Widow'))
        self.assertTrue(s.files[copy_path('Widow')].has_face_dna_blendshapes)
        self.assertFalse(s.files[copy_path('Widow')].has_high_resolution_textures)
        self.assertFalse(s.does_asset_exist(copy_path('Salter')))
        s.fail,s.calls = None,[]
        s.launch(ALL,EPIC,BUILD)
        self.assertEqual(s.operations()[:3],[('texture','Widow'),('build','Widow'),('stage','Salter')])
        self.assertEqual(len(s.classes),5)

    def test_successes_are_reused_in_order(self):
        s = self.studio
        s.launch(ALL,EPIC,BUILD)
        self.assertEqual(s.operations(),[(op,n) for n in NAMES for op in ('stage','rig','texture','build')])
        self.assertEqual(set(s.classes),{blueprint(name) for name in NAMES})
        self.assertEqual([n for op,n in s.calls if op=='close'],NAMES)
        s.calls.clear()
        s.launch(ALL,EPIC,BUILD)
        self.assertEqual(s.operations(),[])
        self.assertFalse(any(op=='save' for op,n in s.calls))
        s.calls.clear()
        s.launch(ALL)
        self.assertEqual(s.calls,[])

    def test_foreign_blueprint_and_modified_right_eye(self):
        s = self.studio
        s.launch('-WitnessStageMarketCast',ALL)
        self.assertEqual(s.operations(),[('stage',n) for n in NAMES])
        data=s.files[copy_path('Miriam')]
        data.eyes_settings.eye_right.iris.primary_color_v=.95
        with self.assertRaises(RuntimeError):
            s.launch(EPIC)
        data.eyes_settings.eye_right.iris.primary_color_v=mh.CAST[0].iris[1]
        s.launch(EPIC,BUILD)
        previous=s.files[blueprint('Miriam')]
        previous.tags['WitnessCast']='previous'
        with self.assertRaises(RuntimeError):
            s.launch(BUILD)
        self.assertIs(previous,s.files[blueprint('Miriam')])

    def test_failed_assembly_retries_without_cloud(self):
        s = self.studio
        s.fail = ('build','Miriam')
        with self.assertRaises(RuntimeError):
            s.launch(EPIC,BUILD,ALL)
        self.assertEqual(s.operations()[-1],('build','Miriam'))
        s.fail,s.calls = None,[]
        s.launch(BUILD)
        self.assertEqual(s.operations(),[('build','Miriam')])
        s.classes[blueprint('Miriam')] = None
        s.calls.clear()
        with self.assertRaises(RuntimeError):
            s.launch(BUILD)
        self.assertEqual(s.operations(),[])
        self.assertIsNone(s.classes[blueprint('Miriam')])

    def test_stage_save_failure_stops_before_cloud(self):
        s = self.studio
        s.fail = ('save','Miriam')
        with self.assertRaises(RuntimeError):
            s.launch(EPIC,ALL)
        self.assertEqual(s.operations(),[('stage','Miriam')])
        self.assertNotIn(copy_path('Miriam'),s.files)

    def test_preserves_previous_unindexed_copy(self):
        s = self.studio
        obsolete = mh.PACKAGE+'/Assemble/Miriam'
        s.files[obsolete] = object()
        historical = s.files[obsolete]
        s.launch(EPIC)
        self.assertIs(s.files[obsolete],historical)
        self.assertIn(copy_path('Miriam'),s.files)


if __name__=='__main__':
    unittest.main()
