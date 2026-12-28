"""Report a trusted-file native handoff after the surrounding battle checks pass.
Not a checkpoint loader or proof of a fresh-client join.
"""
import json,re,struct

def verify_transfer(out,logdir,through):
    packet=(out/'whole.packet').read_bytes()
    assert len(packet)>=128 and packet[:8]==b'TCBP0001'
    total,header=struct.unpack_from('<II',packet,8)
    build,stage,actors,frame,phase,parts=struct.unpack_from('<QIIIII',packet,16)
    assert total==len(packet) and header==128 and phase==1 and parts==7
    directory=[struct.unpack_from('<II',packet,48+i*8) for i in range(7)]
    assert [kind for kind,length in directory]==list(range(7)) and 128+sum(length for kind,length in directory)==total
    logs={role:(logdir/('bt4-'+role+'.log')).read_text(errors='replace') for role in ('host','guest')}
    for role,mode in (('host','sender'),('guest','receiver')):
        stamps=re.findall(r'checkpoint whole transfer: PASS role='+mode+r' frame=(\d+);',logs[role])
        assert stamps==[str(frame)],(role,stamps,frame)
        assert 'checkpoint whole transfer: FAIL' not in logs[role]
    retained=re.findall(r'checkpoint whole retained: PASS actors=(\d+) frame=(\d+);',logs['guest'])
    assert retained==[(str(actors),str(frame))] and 'checkpoint whole retained: FAIL' not in logs['guest']
    for fault in range(1,8):
        assert f'checkpoint whole native roundtrip: PASS stage={fault} fault={fault} actors={actors} frame={frame};' in logs['guest']
    assert 'checkpoint whole native roundtrip: FAIL' not in logs['guest']
    result=dict(passed=True,build=build,stage=stage,actors=actors,frame=frame,packet_bytes=total,section_bytes=[length for kind,length in directory],
                retained=True,compared_through=through,scope='Trusted local file; already-running guest at same frame with equal prepared core; no fresh-client admission or arbitrary-state restoration')
    (out/'whole-transfer-verification.json').write_text(json.dumps(result,indent=2)+'\n')
    return result
