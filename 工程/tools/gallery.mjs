// Extract measured timber runs from the pinned MIT generator. Take the
// south facade of a three-bay loggia; the C++ loft rotates these runs
// around the central octagon and replaces the planar roof and railings.
import {generate} from '../third_party/gujian-yingzao/jiulou.js';
import {writeFileSync} from 'node:fs';
const scene=generate({floors:3,baysX:3,baysZ:3,groundH:5.52,upperH:4.72,bay:3.51,setback:.53,plinthHeight:.72});
let text='';
let records=0;
const classes=['column','plate','ludou','huagong','linggong','ring'];
for(let level=0;level<3;level++){
    const layers=[...new Set(scene.components.filter(c=>c.type==='column').map(c=>c.step))];
    const row=layers[level];
    const columns=scene.components.filter(c=>c.type==='column'&&c.step===row);
    const cz=c=>(c.max[2]+c.min[2])*.5;
    const start=columns[0].min[1];
    const front=Math.min(...columns.map(cz));
    const members=scene.components.filter(c=>{
        if(!classes.includes(c.type)||c.step<row||c.step>row+1)return false;
        if(Math.abs(cz(c)-front)>.56)return false;
        if((c.type==='plate'||c.type==='ring')&&c.max[0]-c.min[0]<2)return false;
        return true;
    });
    const ends=members.filter(c=>c.type==='column').map(c=>(c.min[0]+c.max[0])*.5);
    const half=Math.max(...ends);
    const top=Math.max(...members.map(c=>c.max[1]))-start;
    if(ends.length!==4||!members.some(c=>c.type==='ring')||!members.some(c=>c.type==='linggong'))
        throw Error('Facade members changed');
    text+=[half,top,members.length].join(' ')+'\n';
    for(const c of members){
        const [x,y,z]=c.min,[X,Y,Z]=c.max;
        const record=[classes.indexOf(c.type),(x+X)*.5,(y+Y)*.5-start,front-(z+Z)*.5,X-x,Y-y,Z-z];
        text+=record.map(q=>Number(q.toFixed(7))).join(' ')+'\n';
    }
    records+=members.length;
}
writeFileSync(process.argv[2],text);
console.log('Yuequan framing: %d reusable column and bracket members',records);
