// Repeated room restarts must stay within the same QuickJS heap. These calls
// deliberately share a VM, unlike unrelated scenarios in native.sh.
(()=>{
  const call=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
  for(let i=0;i<32;++i){
    call('lifePreview',i+24);
    for(let n=1;n<4;++n)assert(call('lifeJoin','p'+n));
    call('lifeTick',1,0,0,false,false,.1);
    const view=call('lifePeerSnapshot','p1');
    assert(view.length>2000&&view.length<262144);
  }
})();
