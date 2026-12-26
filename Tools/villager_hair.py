"""Hang each villager's hair from the bone it is attached to, so nothing is bent to the skin each frame.

Eyebrows and eyelashes still follow the skin up close. Run through run_shore.py after an assembly.
"""
import re
import unreal as u
lib = u.EditorAssetLibrary
sub = u.get_engine_subsystem(u.SubobjectDataSubsystem)
find = u.SubobjectDataBlueprintFunctionLibrary.get_object
KEYS = ('BindingType', 'Simulation', 'GlobalInterpolation')


def levels(text):
    """The detail levels inside one hair group's text, and where they sit."""
    start = text.index('LODs=(')+6
    depth, at, out = 0, start, []
    for i in range(start, len(text)):
        depth += (text[i] == '(')-(text[i] == ')')
        if text[i] == '(' and depth == 1:
            at = i+1
        if text[i] == ')' and depth == 0:
            out.append(text[at:i])
        if depth < 0:
            return text[:start], out, text[i:]


for n in ('Salter', 'Miriam', 'Widow', 'Cook', 'Clerk'):
    for h in sub.k2_gather_subobject_data_for_blueprint(u.load_asset(f'/Game/MetaHumans/{n}/BP_{n}')):
        o = find(sub.k2_find_subobject_data_from_handle(h))
        g = o.get_editor_property('groom_asset') if o and 'Groom' in o.get_class().get_name() else None
        if not g:
            continue
        brows = o.get_name().startswith('Eye') and len(g.get_editor_property('hair_groups_cards')) > 0
        groups = g.get_editor_property('hair_groups_lod')
        for k in range(len(groups)):
            group = groups[k]
            head, rows, tail = levels(group.export_text())
            made = []
            for i, row in enumerate(rows):
                keep = [p for p in row.split(',') if p and p.split('=')[0] not in KEYS]
                keep += ['BindingType='+('Skinning' if brows and i < 3 else 'Rigid'), 'Simulation=Disable', 'GlobalInterpolation=Disable']
                made.append('('+','.join(keep)+')')
            group.import_text(head+','.join(made)+tail)
            groups[k] = group
        g.set_editor_property('hair_groups_lod', groups)
        assert g.get_path_name().startswith(f'/Game/MetaHumans/{n}/'), g.get_path_name()
        assert lib.save_loaded_asset(g, False)
        text = g.get_editor_property('hair_groups_lod')[0].export_text()
        u.log(f'CHECK {n} {o.get_name()[:9]} {g.get_name()} at={o.get_editor_property("attachment_name")} cards={len(g.get_editor_property("hair_groups_cards"))} levels={len(levels(text)[1])} rigid={text.count("Rigid")} still={text.count("Simulation=Disable")} flat={text.count("GlobalInterpolation=Disable")}')
