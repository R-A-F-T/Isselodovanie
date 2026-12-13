// The embedded VM has no Node standard library.
globalThis.assert=(value,reason)=>{if(!value)throw new Error(reason||'Assertion failed');};
assert.equal=(a,b,reason)=>assert(Object.is(a,b),reason||JSON.stringify([a,b]));
assert.deepEqual=(a,b,reason)=>assert.equal(JSON.stringify(a),JSON.stringify(b),reason);
