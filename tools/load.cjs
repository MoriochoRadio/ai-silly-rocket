// 노드에서 브라우저용 파일을 읽어 들인다
const fs=require('fs'),path=require('path'),vm=require('vm');
module.exports=function(...files){for(const f of files)vm.runInThisContext(fs.readFileSync(path.join(__dirname,'..',f),'utf8'),{filename:f});return globalThis;};
