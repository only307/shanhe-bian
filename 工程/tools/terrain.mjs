// Use Mapbox's RTIN implementation offline. No runtime LOD transitions at the
// skyline or tessellation seams in reflections. Input and output are local.
import {readFileSync,writeFileSync} from 'node:fs';
import Martini from '../third_party/martini/index.js';
const [input,output,grid,error]=process.argv.slice(2);
const bytes=readFileSync(input);
const tile=new Martini(+grid).createTile(new Float32Array(bytes.buffer,bytes.byteOffset,bytes.length/4));
const {vertices,triangles}=tile.getMesh(+error);
const count=new Uint32Array([vertices.length/2,triangles.length]);
writeFileSync(output,Buffer.concat([count,vertices,triangles].map(a=>Buffer.from(a.buffer))));

