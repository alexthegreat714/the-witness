// CPU checks for LakeSound's source assets and the Rev03 distance model.
// Run with node Tools/test_lake_audio.mjs. Supply a Windows UFS manifest
// as the optional argument to check the staged maps and mono cues too.
import assert from 'node:assert/strict';
import {readFileSync, readdirSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';

const root=fileURLToPath(new URL('../',import.meta.url));
const read=name=>readFileSync(join(root,name),'utf8');
const runtime=read('Unreal/Source/WitnessLake/LakeSound.cpp');
const profile=read('Unreal/Source/Witness/ShoreMix.inl');
const manifest=process.argv[2] ? readFileSync(process.argv[2],'utf8').replaceAll('\\','/') : null;
for (const map of ['FirstCatch/Kinneret','LakeRegion/LakeRegion']) {
    if (manifest) assert.ok(manifest.includes('/Content/'+map+'.umap'),map);
}
for (const name of ['Foreshore','Hullwash']) {
    const asset='FirstCatch/Finish/Audio/Cove'+name;
    assert.ok(runtime.includes('/Game/'+asset+'.Cove'+name));
    if (manifest) assert.ok(manifest.includes('/Content/'+asset+'.uasset'),asset);
    const wav=readFileSync(join(root,'ArtSource/LandingAudio/Cove'+name+'.wav'));
    assert.equal(wav.toString('ascii',8,12),'WAVE');
    assert.equal(wav.readUInt16LE(22),1,'Positional cues should be mono');
    assert.equal(wav.readUInt16LE(34),16);
    const audio=wav.indexOf('data')+8;
    let power=0;
    for(let i=audio;i<wav.length;i+=2)power+=(wav.readInt16LE(i)/32768)**2;
    assert.ok(power>0);
    const [trim,radius,db,air,hz]=profile.split('COVE_SOUND('+name+',')[1].split(')')[0].split(',').map(Number);
    const distance=Number(runtime.split('Falls('+name+'.Radius,')[1].split(',')[0]);
    const scale=Number(runtime.split('f*'+name+'.Trim*')[0].split('?').pop().split(':').pop());
    const levels=[1,5,10,15,20,26,50].map(m=>{
        const d=Math.max(0,m*100-radius);
        return d>=distance ? 0 : trim*scale*10**(db*d/(20*distance));
    });
    assert.ok(levels[0]>.2&&levels[0]<.4&&levels[0]>levels[1]&&levels[1]>levels[2]&&levels[2]>levels[3]);
    assert.ok(levels[4]<.05*levels[0]);
    assert.equal(levels[5],0);
    assert.equal(levels[6],0);
    assert.ok(air<distance&&hz<1000);
    console.log(name,'predicted gain at 1/5/10/15/20/26/50 m',levels.map(n=>n.toFixed(3)).join(' '));
}
for(const hook of ['ENaturalSoundFalloffMode::Silent','T.bEnableOcclusion=true','T.OcclusionLowPassFilterFrequency',
    'if(Loud>0&&!At.IsZero())','(*End<-8)==bOverWater','bOverWater&&Me->bSeated&&!Me->bSwims',
    'Me.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()'])assert.ok(runtime.includes(hook),hook);
assert.ok(!runtime.includes('Shore.IsZero()?At:Shore'));

// Audit reuse candidates only. Even an exact match still needs a human
// delivery check and validation of the corresponding track before wiring.
const old=Object.values(JSON.parse(read('Unreal/SourceAudio/Street/cast.json'))).map(v=>[v.actor,v.text]);
const cues=Object.values(JSON.parse(read('ArtSource/FisherVoice/cast.json')).cues);
const norm=s=>s.toLowerCase().replace(/[^a-z0-9]/g,'');
const parts=old.concat(cues.flatMap(cue=>cue.parts));
const lines=new Set(parts.map(([who,words])=>norm(who)+'|'+norm(words)));
let count=0,matched=0;
for(const filename of readdirSync(join(root,'ArtSource/Story')).filter(f=>f.endsWith('.ink'))) {
    const ink=read('ArtSource/Story/'+filename);
    for(const [,words,who] of ink.matchAll(/^\s*"([^"\n]+)"\s*#speaker:([\w-]+)/gm)) {
        count++;
        if(lines.has(norm(who)+'|'+norm(words)))matched++;
    }
}
assert.ok(count>0&&parts.length>0);
console.log('PASS',manifest?'staged maps and cues,':'source only,','waveforms and distance model.',parts.length,'legacy lines,',count,'tagged campaign lines,',matched,'matching candidates.');
