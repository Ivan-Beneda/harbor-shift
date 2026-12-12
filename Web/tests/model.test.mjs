import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { zstdDecompressSync } from 'node:zlib';

const studio=new URL('../art/tug.blend',import.meta.url);
const model=new URL('../art/tug.glb',import.meta.url);
const expected={title:'Harbor Shift',triangles:5548,groups:12};

test('editable scene contains no absolute home directory, including old file browser buffers', async()=>{
  const stored=await readFile(studio);
  const bytes=stored.subarray(0,7).toString('ascii')==='BLENDER'?stored:zstdDecompressSync(stored);
  assert.equal(bytes.subarray(0,7).toString('ascii'),'BLENDER');
  assert.ok(bytes.length>800000);
  const raw=bytes.toString('latin1').replaceAll('\0','').replaceAll('\\','/');
  // Test raw blocks as well as file links. A shorter field may retain a
  // tail such as "Users/..." after the first NUL in a fixed-size buffer.
  assert.equal(/(?:[a-z]:)?\/?(?:users|home)\/[a-z0-9._-]+\//i.test(raw),false);
  assert.equal(/[a-z]:\/(?:documents and settings|onedrive|desktop|temp)\//i.test(raw),false);
});

test('exported model is self-contained with the expected triangle and finish counts', async()=>{
  const bytes=await readFile(model);
  assert.equal(bytes.toString('ascii',0,4),'glTF');
  assert.equal(bytes.readUInt32LE(4),2);
  assert.equal(bytes.readUInt32LE(8),bytes.length);
  assert.equal(bytes.toString('ascii',16,20),'JSON');
  const json=JSON.parse(bytes.toString('utf8',20,20+bytes.readUInt32LE(12)));
  assert.equal(json.asset.copyright,expected.title);
  assert.equal(json.scenes.length,1);
  assert.equal(json.meshes.length,expected.groups);
  assert.ok([...json.buffers,...(json.images??[])].every(item=>!item.uri));
  const indices=json.meshes.flatMap(mesh=>mesh.primitives).reduce((sum,p)=>{
    assert.equal(p.mode??4,4);
    assert.ok(json.materials[p.material]);
    return sum+json.accessors[p.indices].count;
  },0);
  assert.equal(indices,expected.triangles*3);
});
