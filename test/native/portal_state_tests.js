// Exercise the real embedded portal script with controlled network completion.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
class Element {
  constructor(){this.disabled=false;this.events={};this.dataset={};this.files=[];this.classList={toggle(){}}}
  addEventListener(name,fn){this.events[name]=fn}
  append(){}
  replaceChildren(){}
}
async function main(){
  const elements=new Map(), buttons=[], responses=[], urls=[];
  const get=id=>{if(!elements.has(id))elements.set(id,new Element());return elements.get(id)};
  const document={getElementById:get,createElement(tag){const e=new Element();if(tag==='button')buttons.push(e);return e},querySelectorAll(){return buttons}};
  let request;
  class XHR {
    constructor(){request=this;this.upload={};}
    open(){}
    setRequestHeader(){}
    send(){}
  }
  const fetch=(url)=>new Promise(resolve=>{urls.push(url);responses.push(resolve)});
  const context={document,fetch,XMLHttpRequest:XHR,FormData:class{append(){}},confirm:()=>true};
  vm.runInNewContext(fs.readFileSync(process.argv[2],'utf8'),context);
  const session=()=>({ok:true,json:async()=>({token:'test',mounted:true,free:10000,limits:{minBytes:10,maxBytes:100,slots:3},games:[{id:'demo',title:'Demo',version:1,worlds:1}]})});
  const settle=()=>new Promise(resolve=>setImmediate(resolve));
  responses.shift()(session());await settle();
  assert.equal(buttons.length,2);assert.equal(buttons[1].textContent,'Delete');
  const deleting=buttons[1].events.click();
  assert.equal(urls.at(-1),'/remove?id=demo');
  assert.equal(get('done').disabled,true);
  responses.shift()({ok:true,text:async()=> 'Deleted'});await settle();
  responses.shift()(session());await deleting;
  assert.equal(get('done').disabled,false);
  const choose=()=>{get('file').files=[{name:'test.arcade',size:20}];get('file').events.change()};
  const submit=()=>get('form').events.submit({preventDefault(){}});
  choose();assert.equal(get('upload').disabled,false);
  submit();assert.equal(get('done').disabled,true);
  request.status=200;request.responseText='Installed';
  const complete=request.onload();
  // Upload response arrived but the catalog request is still outstanding.
  assert.equal(get('done').disabled,true);
  assert.equal(get('file').disabled,true);
  const previous=request;submit();assert.equal(request,previous);
  responses.shift()(session());await complete;
  assert.equal(get('done').disabled,false);
  choose();submit();request.onabort();assert.equal(get('upload').disabled,false);
  submit();request.status=200;const failed=request.onload();
  responses.shift()({ok:false});await failed;
  assert.equal(get('done').disabled,true);
  assert.ok(buttons.every(b=>b.disabled));
  console.log('PASS portal upload lock, server limits, abort and failed refresh');
}
main().catch(e=>{console.error(e);process.exitCode=1});
