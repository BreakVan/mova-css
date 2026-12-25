// Збіраем пераклады ў адзін загаловак для кампілятара C.
const fs = require('fs'), assert = require('assert');
const maps = fs.readdirSync('maps').filter(x=>/^(cs|de)_\w+\.txt$/.test(x)).sort();
assert.equal(maps.length,18);
const names = ['cstrike','gameui','serverbrowser','vgui','platform'];
const files = names.map(n=>'resource/'+n+'_english.txt').concat(
  ['resource/motd_default.txt','resource/motd_text_default.txt','resource/titles.txt','assets/startup_loading.vtf'],
  maps.map(x=>'maps/'+x));
const dict=new Map();
let lines=['#pragma once'];
for (const [i,file] of files.entries()) {
  const b=fs.readFileSync(file);
  if(i<5){
    const text=b.toString('utf16le');
    assert(text.startsWith('\uFEFF"lang"'));
    const rows=text.split('\r\n').slice(5,-3);
    const keys=new Set();
    for(const row of rows){
      const m=row.match(/^\t\t"([^"]+)"\t"([^"]*)"$/);
      assert(m,row);
      assert(!keys.has(m[1].toLowerCase()),m[1]);
      keys.add(m[1].toLowerCase());
      dict.set(m[1].toLowerCase(),m[2]);
    }
    if(i===2)assert(keys.size>=213 && keys.has('serverbrowser_addserver'));
    console.log(file,keys.size);
  }
  lines.push('static const unsigned char data'+i+'[] = {');
  for(let j=0;j<b.length;j+=64)lines.push(b.subarray(j,j+64).join(',')+',');
  lines.push('0,0};');
}
lines.push('static const wchar_t *const mapNames[] = {',...maps.map(n=>'L"\\\\'+n+'",'),'};',
  'static const unsigned char *const packed[] = {'+files.map((_,i)=>'data'+i).join(',')+'};',
  'static const unsigned int sizes[] = {'+files.map((_,i)=>'sizeof(data'+i+')-2').join(',')+'};');
lines.push("static const wchar_t *const tokens[][2] = {");
for(const key of [...dict.keys()].sort()) lines.push("{L"+JSON.stringify(key)+",L"+JSON.stringify(dict.get(key)).replace(/\\u00([0-9a-f]{2})/g,(_,n)=>"\\"+parseInt(n,16).toString(8).padStart(3,"0"))+"},");
lines.push("};");
fs.writeFileSync('bundle.h',lines.join('\n'));
