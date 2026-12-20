"""Display-only suffix, installed after all optimization components are ready."""
import hashlib,json
from pathlib import Path

HERE=Path(__file__).resolve().parent
DIGEST='acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38'
RVA=0xfd2489
BEFORE=bytes.fromhex('4c8d0520ac5601')
LABEL='(+MLOPT)'
FORMAT_RVA=0xfd2020
FORMAT_SIZE=1347
FORMAT_SHA256='1388ed694fbb776134c4f80f577f5190cc5d0a068337d6cd6703192de860de64'

def formatter_bytes(pe):
    data=pe.get_data(FORMAT_RVA,FORMAT_SIZE)
    if len(data)!=FORMAT_SIZE or hashlib.sha256(data).hexdigest()!=FORMAT_SHA256:
        raise ValueError('Changed version-display function')
    return data

FUNCTION_GUARD=r'''
const markerFunction=Process.getModuleByName(cfg.module).base.add(cfg.function_guard.rva);
const markerFunctionBytes=new Uint8Array(markerFunction.readByteArray(cfg.function_guard.bytes.length));
if(cfg.function_guard.bytes.some((b,i)=>b!==markerFunctionBytes[i]))
    throw Error('Version marker whole-function guard');
'''

def source(exe,boosted=False,compatibility=None):
    raw=Path(exe).read_bytes()
    # The current portable edition is researched for Stellaris 4.6.2.
    if compatibility is None:
        if hashlib.sha256(raw).hexdigest()!=DIGEST:return None
    else:
        from compatibility import check_launch_file
        if not compatibility.enabled('_marker'):return None
        check_launch_file(exe,compatibility)
    import pefile
    with pefile.PE(data=raw,fast_load=True) as pe:
        footprint=formatter_bytes(pe)
        if pe.get_data(RVA,len(BEFORE))!=BEFORE:
            raise ValueError('Changed version-display instruction')
        if pe.get_data(0x253d0b0,2)!=b')\0':
            raise ValueError('Changed version-display suffix')
    label='(+MLOPT*)' if boosted else LABEL
    if compatibility is not None and compatibility.disabled:
        label=label[:-1]+':partial)'
    config=dict(module='stellaris.exe',rva=RVA,before=list(BEFORE),suffix=') '+label,label=label,
                function_guard=dict(rva=FORMAT_RVA,bytes=list(footprint)))
    return 'const cfg='+json.dumps(config)+';\n'+FUNCTION_GUARD+(HERE/'version_marker.js').read_text(encoding='utf-8')
