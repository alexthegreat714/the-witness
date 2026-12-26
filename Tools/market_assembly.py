"""Witness market cast only. Default is a local readback. --epic explicitly opts into Creator cloud services."""
import sys
from pathlib import Path
import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
import market_metahumans as mh

flags = {flag.lower() for flag in u.SystemLibrary.get_command_line().split()}
online = '-witnessepicmarketrig' in flags
stage = '-witnessstagemarketcast' in flags
build = '-witnessbuildmarketcast' in flags
lib = u.EditorAssetLibrary
api = u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)


def save(asset):
    if not lib.save_loaded_asset(asset,False):
        raise RuntimeError('Save failed for '+asset.get_name())


def process(role):
    name,digest = mh.identity(role,'Groom')
    src = mh.PACKAGE+'/'+name
    # Earlier copies did not carry the role index. Preserve them and stage
    # from the checked source in a recipe-specific folder for each casting.
    path = mh.PACKAGE+'/Assemble/'+digest[:10]+'/'+role.name
    existing = lib.does_asset_exist(path)
    index = str(mh.CAST.index(role))
    def validate(candidate):
        if (not isinstance(candidate,u.MetaHumanCharacter)
                or lib.get_metadata_tag(candidate,'WitnessCast')!=digest
                or lib.get_metadata_tag(candidate,'MarketIndex')!=index
                or not all(abs(eye.iris.primary_color_u-role.iris[0])<=.001 and
                           abs(eye.iris.primary_color_v-role.iris[1])<=.001
                           for eye in (candidate.eyes_settings.eye_left,candidate.eyes_settings.eye_right))):
            raise RuntimeError('Missing or incorrect character for '+role.name)
        mh.selections(candidate,role)

    asset = u.load_asset(path if existing else src)
    validate(asset)
    if build and not existing and not online:
        raise RuntimeError('Assembly requires a staged copy of '+role.name)
    if (online or stage) and not existing:
        asset = lib.duplicate_asset(src,path)
        if not asset or asset.get_path_name().split('.')[0]!=path:
            raise RuntimeError('Could not stage '+path)
        lib.set_metadata_tag(asset,'WitnessCast',digest)
        lib.set_metadata_tag(asset,'MarketIndex',index)
        validate(asset)
        save(asset)
    def state():
        rigged = asset.get_editor_property('has_face_dna_blendshapes')
        textured = asset.get_editor_property('has_high_resolution_textures')
        u.log(f'CHECK {role.name} blendshapes={rigged} textures={textured}')
        return rigged,textured

    rigged,textured = state()
    if not (online or build):
        return
    if not api.try_add_object_to_edit(asset):
        raise RuntimeError('Cannot edit '+path)
    try:
        if online and not rigged:
            request = u.MetaHumanCharacterAutoRiggingRequestParams()
            request.blocking = True
            request.report_progress = False
            request.rig_type = u.MetaHumanRigType.JOINTS_AND_BLEND_SHAPES
            u.log('CHECK requesting Creator face rig for '+role.name)
            api.request_auto_rigging(asset, request)
            rigged,textured = state()
            if not rigged:
                raise RuntimeError('Creator did not return a blendshape rig for '+role.name)
            save(asset)
        if online and not textured:
            request = u.MetaHumanCharacterTextureRequestParams()
            request.blocking = True
            request.report_progress = False
            u.log('CHECK requesting Creator textures for '+role.name)
            api.request_texture_sources(asset, request)
            rigged,textured = state()
            if not textured:
                raise RuntimeError('Creator did not return textures for '+role.name)
            save(asset)
        if not (rigged and textured and api.can_build_meta_human(asset,False)):
            raise RuntimeError('Assembly prerequisites missing for '+role.name)
        u.log('CHECK ready for assembly '+role.name)
        if build:
            dest = '/Game/MetaHumans/'+role.name+'/BP_'+role.name
            if lib.does_asset_exist(dest):
                if not lib.load_blueprint_class(dest):
                    raise RuntimeError('Preserved incomplete asset '+dest)
                if lib.get_metadata_tag(u.load_asset(dest),'WitnessCast')!=digest:
                    raise RuntimeError('Preserved unrelated or older blueprint '+dest)
                u.log('CHECK preserved existing blueprint '+dest)
                return
            # Creator paints a modern vest on the chest unless told otherwise.
            settings = asset.skin_settings
            skin = settings.skin
            skin.show_top_underwear = False
            settings.skin = skin
            api.commit_skin_settings(asset,settings)
            if not all(state()):
                raise RuntimeError('Skin change dropped the rig or textures of '+role.name)
            mh.finish_character(u,api,asset,role)
            params = u.MetaHumanCharacterEditorBuildParameters()
            params.pipeline_type = u.MetaHumanDefaultPipelineType.OPTIMIZED
            params.pipeline_quality = u.MetaHumanQualityLevel.HIGH
            params.absolute_build_path = '/Game/MetaHumans'
            params.common_folder_path = '/Game/MetaHumans/Common'
            params.enable_wardrobe_item_validation = False
            try:
                api.build_meta_human(character=asset, params=params)
            except RuntimeError as e:
                # The stock control rig logs this while it is copied, after a good build.
                if 'Face_ControlBoard_CtrlRig : Cannot break link' not in str(e):
                    raise
                u.log_warning('Control rig copy: '+str(e))
            if not lib.does_asset_exist(dest) or not lib.load_blueprint_class(dest):
                raise RuntimeError('No assembled class '+dest)
            if not lib.save_directory('/Game/MetaHumans',False,True):
                raise RuntimeError('Could not save the assembled parts for '+role.name)
            parts = [p for p in lib.list_assets('/Game/MetaHumans/'+role.name) if 'BP_' not in p]
            if len(parts)<6:
                raise RuntimeError('Assembly saved only '+str(len(parts))+' parts for '+role.name)
            assembled = u.load_asset(dest)
            lib.set_metadata_tag(assembled,'WitnessCast',digest)
            save(assembled)
            u.log('CHECK assembled '+dest)
    finally:
        if api.is_object_added_for_editing(asset):
            api.remove_object_to_edit(asset)


if Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()!=mh.PROJECT.parent.resolve():
    raise RuntimeError('Expected the current Witness project')
if [r.name for r in mh.CAST]!=['Miriam','Widow','Salter','Cook','Clerk']:
    raise RuntimeError('Unexpected market cast')
chosen = [r for r in mh.CAST if '-witnessrole='+r.name.lower() in flags]
for member in (mh.CAST if '-witnessallmarketcast' in flags else chosen or mh.CAST[:1]):
    process(member)

