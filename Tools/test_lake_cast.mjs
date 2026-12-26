// Run with node Tools/test_lake_cast.mjs. Validates the shipped source assets
// and hook names without the editor. Rendering still requires the cooked test.
import assert from 'node:assert/strict';
import {readFileSync, readdirSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';

const project = fileURLToPath(new URL('../Unreal/', import.meta.url));
const source = name => readFileSync(join(project, 'Source/WitnessLake', name), 'utf8');
const asset = name => {
    const data = readFileSync(join(project, 'Content', name + '.uasset'));
    assert.ok(data.length > 256 && !data.subarray(0, 7).equals(Buffer.from('version')), 'Missing LFS content in ' + name);
    return data;
};
const anim = source('LakeFacial.cpp');
const mission = source('LakeMission.cpp');
const skeleton = asset('MetaHumans/Common/Face/Face_Archetype_Skeleton');
const curves = new Set(anim.match(/CTRL_expressions_[a-zA-Z]+/g));
assert.ok(curves.size >= 19);
for (const name of curves) {
    assert.ok(skeleton.includes(name), 'Unavailable RigLogic control ' + name);
    if (name.endsWith('L')) assert.ok(curves.has(name.slice(0, -1) + 'R'), 'Unpaired ' + name);
}
for (const action of ['eyeLookLeft', 'eyeLookRight', 'eyeLookUp', 'eyeLookDown', 'eyeBlink']) {
    assert.ok(anim.includes(`Pair(TEXT("CTRL_expressions_${action}L"),TEXT("CTRL_expressions_${action}R"),`));
}
const rough = 'Roughness Global Offset Post-Bake';
assert.ok(asset('MetaHumans/Common/Lookdev_UHM/Skin/Materials/M_skin_unified_baked').includes(rough));
assert.ok(mission.includes(rough));
for (const kind of ['Miriam','Salter','Clerk','Widow','Cook']) {
    asset(`MetaHumans/${kind}/BP_${kind}`);
    const faces = readdirSync(join(project,'Content/MetaHumans',kind,'Face/Materials'));
    assert.ok(faces.some(name=>name.includes('Face_Skin_Baked')));
    for (const move of ['Idle','Walk']) asset(`FirstCatch/Villagers/A_${kind}_${move}`);
}
for (const move of ['Kneel','Run']) asset('FirstCatch/Villagers/A_Clerk_' + move);
assert.ok(source('LakeScene.cpp').includes('P.Speaker(Name)'));
assert.ok(mission.includes('Pivot.Advance(') && mission.includes('Expression->Look'));
assert.ok(mission.includes('Me->bIsCrouched') && mission.includes('LineTraceTestByChannel(Eyes,Man'));
assert.ok(anim.includes('1.1f+.052f*S.Len()') && source('LakeStory.cpp').includes('1.1f+.052f*Line.Len()'),
          'Synchronize caption duration with the speech clock');
console.log(`PASS ${curves.size} facial controls, paired gaze, material parameter, 5 cast assets, 12 movement clips and speech timing contract`);
