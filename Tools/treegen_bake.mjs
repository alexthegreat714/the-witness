// Offline authoring bridge. Use the pinned TreeGen Studio runtime, then pass
// seam-preserving indexed geometry, wind attributes and PBR maps to UE Python.
const shore=process.argv.includes('--v29')
const studio=shore?'Studio29':'Studio'
const {createTree}=await import(`../ArtSource/TreeGen/${studio}/src/tree.js`)
const {createMeshLOD}=await import(`../ArtSource/TreeGen/${studio}/src/lod.js`)
import {deflateSync, crc32} from 'node:zlib'
import {mkdirSync,writeFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
import assert from 'node:assert/strict'
const dest=fileURLToPath(new URL(shore?'../ArtSource/TreeGen/Marsh/':'../ArtSource/TreeGen/Export/',import.meta.url))
mkdirSync(dest,{recursive:true})
const save=(name,buf)=>writeFileSync(dest+name,buf)
const be=i=>{let b=Buffer.alloc(4);b.writeUInt32BE(i);return b}
function chunk(type,data){
  const part=Buffer.concat([Buffer.from(type),data])
  return Buffer.concat([be(data.length),part,be(crc32(part))])
}
function png({width:w,height:h,data},rgba){
  assert.equal(data.length,w*h*4)
  const channels=rgba?4:3
  const rows=Buffer.alloc(h*(w*channels+1))
  for(let y=0,o=0;y<h;y++){
    o++
    for(let x=0;x<w;x++)for(let c=0;c<channels;c++)rows[o++]=data[(y*w+x)*4+c]
  }
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',Buffer.concat([be(w),be(h),Buffer.from([8,rgba?6:2,0,0,0])])),
    chunk('IDAT',deflateSync(rows)),chunk('IEND',Buffer.alloc(0))])
}
// Near specimens retain the full crown. Distant versions use TreeGen's
// linked branch reduction and share the original materials and seed.
const catalogue=shore?[
  ['Carob','Carob',572,.105,{surfaceRoots:.82,leaf:'#3b592a',tips:'#a1ae6a'}],
  ['Myrtle','Myrtle',620,.035,{}],
  ['Rockrose','Sage-leaved Rockrose',366,.025,{}],
  ['Poppy','Common Poppy',173,.5,{tips:'#c73926'}],
  ['Yarrow','Common Yarrow',294,.5,{}],
  ['Brome','Cheatgrass',15,.7,{}],
  ['Reed','Common Reed',251,.55,{}]
]:[
  ['Courtyard','Mediterranean Olive',413,1,{start:.32,leafSize:.246,density:1.79,spread:.755,leaf:'#57643c',tips:'#bac395'}],
  ['Netshade','Mediterranean Olive',732,1,{start:.34,leafSize:.253,density:1.78,spread:.82,twist:1.1,leaf:'#515f3a',tips:'#bbc89a'}],
  ['Quay','Date Palm',801,1,{leaf:'#586b3e',tips:'#c6c780',lean:.06}],
  ['Oasis','Date Palm',37,.31,{leaf:'#506141',tips:'#aaaf6c',lean:.11}],
  ['Rosemary','Rosemary',932,.047,{}],
  ['Oleander','Oleander',677,.12,{}],
  ['Thyme','Garden Thyme',215,.008,{}],
  ['Bulrush','Common Bulrush',461,.11,{}]
]
const models={}
for(const [key,species,seed,detail,custom] of catalogue){
  const treeSpecies=key==='Courtyard'||key==='Netshade'||key==='Oasis'||key==='Quay'||key==='Carob'
  const opts={species,seed,resolution:treeSpecies?512:256,barkResolution:treeSpecies?1024:256,...custom}
  const t=createTree(opts)
  assert.equal(t.recipe.species,species)
  const maxY=t.bounds.max.y
  const levels=[[key,detail]]
  if(treeSpecies && key!=='Oasis' && !shore)levels.push([key+'Grove',.044])
  for(const [name,reduction] of levels){
    const model=models[name]={species,seed,detail:reduction,options:opts,height:maxY*100,parts:[]}
    const group=reduction===1?t:createMeshLOD(t,reduction)
    for(let j=0;j<2;j++){
      const {geometry:g}=group.children[j]
      if(!g.index.count)continue
      const leaf=j===1, kind=leaf?'leaf':'bark', material=key+(leaf?'Leaf':'Bark')
      if(name===key){
        for(const [slot,suffix] of [['albedo','Color'],['normal','Normal'],['orm','Rough']])
          save(material+suffix+'.png',png(t.maps[kind][slot].image,slot==='albedo'&&leaf))
      }
      const {position:p,uv,color,wind}=g.attributes
      const verts=p.count,idx=g.index.array
      const data=new Float32Array(14*verts)
      for(let i=0;i<verts;i++){
        const v=i*14
        data.set([p.getX(i)*100,p.getZ(i)*100,p.getY(i)*100,
          uv.getX(i),uv.getY(i),color.getX(i),color.getY(i),color.getZ(i),
          ...(wind?Array.from(wind.array.subarray(i*4,i*4+4),x=>x/255):[0,0,0,0]),
          Math.max(0,p.getY(i)/maxY),maxY],v)
      }
      assert(data.every(Number.isFinite)&&idx.every(x=>x<verts)&&idx.length%3===0)
      const file=name+(leaf?'Leaf':'Bark')
      save(file+'.bin',Buffer.concat([Buffer.from(new Uint32Array([verts,idx.length/3]).buffer),
        Buffer.from(data.buffer),Buffer.from(new Uint32Array(idx).buffer)]))
      model.parts.push({file,material,verts,triangles:idx.length/3,leaf})
      if(group!==t)g.dispose()
    }
    console.log(name,model.parts.map(p=>p.triangles),t.bounds.min.toArray().map(x=>+x.toFixed(2)),t.bounds.max.toArray().map(x=>+x.toFixed(2)))
  }
  t.dispose()
}
save('models.json',JSON.stringify(models,null,2)+'\n')
