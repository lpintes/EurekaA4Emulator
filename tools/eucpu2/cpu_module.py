"""EUDIAG1 CPU probes; generated reference vectors, no emulated-CPU oracle.

Zilog AN971800100, March 1994, p.6-2 documents two real differences:
DAA after DEC 00 produces F9 on Z180, 99 on Z80; RLD/RRD flags describe
memory on Z180 but A on Z80. UM005001 labels F bits 3/5 unused.

DAA correctness vectors contain ONLY states reachable after ADC/SBC of
valid packed-BCD operands 00..99. Their results are derived from decimal
arithmetic, independently of the instruction's correction algorithm.
CCF references differ: Z180 resets H; Z80 copies old C to H.
DAA legal BCD states use the same reference in the two comparison columns.
RLD/RRD compare both documented variants; mismatch is not a chip verdict.
"""
from itertools import product

MASK = 0xD7
SOURCES = [
    'https://www.zilog.com/docs/z180/appnotes/z180qa.pdf',
    'https://computers.baffa.tec.br/pages/datasheet/zilog_z80180_family.pdf#page=249',
    'https://www.zilog.com/docs/z180/z180um.pdf',
    'https://www.zilog.com/docs/z80/um0080.pdf',
]

def szp(value):
    return (value & 0x80) | (0x40 if value == 0 else 0) | (4 if value.bit_count() % 2 == 0 else 0)

def packed(n):
    return ((n // 10) << 4) | n % 10

def vectors():
    # A,F,M,Aexpected,F180,Mexpected,F80. 3/5 do not take part in comparison.
    result = {}
    ccf=[]
    for av, carry in product(range(256), range(2)):
        f=(av & 0xD6) | carry
        out180=(f & 0xC4) | (carry ^ 1)
        out80=out180 | (carry << 4)
        ccf.append((av,f,0,av,out180,0,out80))
    result['CCF']=ccf
    legal={}
    for x,y,carry,subtract in product(range(100),range(100),range(2),range(2)):
        bx,by=packed(x),packed(y)
        raw = bx-by-carry if subtract else bx+by+carry
        av=raw & 255
        f=(2 if subtract else 0) | (int(raw < 0 or raw > 255)) | ((bx ^ by ^ av) & 0x10)
        decimal=x-y-carry if subtract else x+y+carry
        adjusted=packed(decimal % 100)
        of=szp(adjusted) | (2 if subtract else 0) | int(decimal < 0 or decimal > 99) | ((av ^ adjusted) & 0x10)
        entry=(av,f,0,adjusted,of,0,of)
        if (av,f) in legal:
            assert legal[(av,f)] == entry, 'Reference inconsistency'
        legal[(av,f)]=entry
    result['DAA']=sorted(legal.values())
    for kind in ('RLD','RRD'):
        rows=[]
        # All 256 memory values, three accumulator patterns, both carry
        # states across alternating input bytes; no claim of 2^17 coverage.
        for av,m in product((0x00,0x0f,0x80),range(256)):
            carry=m&1
            f=0xD6|carry  # H/N initially set; S/Z/P initially set.
            if kind=='RLD':
                oa=(av&0xf0)|(m>>4);om=((m<<4)|(av&15))&255
            else:
                oa=(av&0xf0)|(m&15);om=(m>>4)|((av&15)<<4)
            rows.append((av,f,m,oa,szp(om)|carry,om,szp(oa)|carry))
        result[kind]=rows
    return result


def emit_cpu(a):
    rows=vectors()
    texts=[]
    def line(label,text):
        assert len(text)<126
        texts.append((label,text+'$'))
    def log(label):
        a.de(label);a.call('log_line')
    def word_set(label,value):
        a.hl(value);a.absop(0x22,label)
    def byte_field(src,label,offset):
        a.ld_a(src);a.hl(label);a.de(offset);a.emit(0x19);a.call('hex2')
    def word_field(src,label,offset):
        a.absop(0x2a,src);a.emit(0x7c);a.hl(label);a.de(offset);a.emit(0x19);a.call('hex2')
        a.ld_a(src);a.hl(label);a.de(offset+2);a.emit(0x19);a.call('hex2')

    a.label('test_cpu')
    log('cpu_intro')
    for name in rows:a.call('cpu_run_'+name)
    a.call('cpu_daa_probe')
    a.emit(0xc9)
    line('cpu_intro','CPU F_MASK=D7; BAD180/BAD80 are model differences. DAA uses legal BCD states; no expanded RAM.')

    for name,vector in rows.items():
        p='cpu_'+name
        summary=f'CPU {name} N={len(vector):04X} BAD180=XXXX BAD80=XXXX'
        detail=f'CPU {name} FIRST180 IN_AF=XX/XX M=XX OUT_AF=XX/XX M=XX EXP_AF=XX/XX M=XX ALT_F=XX MASK=D7'
        a.label('cpu_run_'+name)
        word_set('cpu_ptr',p+'_table');word_set('cpu_left',len(vector))
        word_set('cpu_bad180',0);word_set('cpu_bad80',0)
        a.label(p+'_loop')
        # Copy reference row into a fixed private 7-byte buffer.
        a.absop(0x2a,'cpu_ptr');a.de('cpu_row');a.emit(0x01,7,0,0xed,0xb0)
        a.absop(0x22,'cpu_ptr')
        a.ld_a('cpu_row_m');a.st_a('cpu_mem')
        # Preserve original IFF2, disable IRQ only across AF setup/opcode/capture.
        a.emit(0xed,0x57,0xf3,0xf5)
        # AF contains exact requested A/F, independent of preceding flags.
        a.ld_a('cpu_row_a');a.emit(0x47)
        a.ld_a('cpu_row_f');a.emit(0x4f)
        a.hl('cpu_mem');a.emit(0xc5,0xf1)
        a.label(p+'_opcode')
        if name=='CCF':a.emit(0x3f)
        elif name=='DAA':a.emit(0x27)
        elif name=='RLD':a.emit(0xed,0x6f)
        else:a.emit(0xed,0x67)
        a.emit(0xf5,0xc1) # capture flags before any flag-changing instruction
        a.emit(0xf1);a.jp(p+'_irq_restored',0xe2);a.emit(0xfb)
        a.label(p+'_irq_restored')
        a.emit(0x78);a.st_a('cpu_actual_a')
        a.emit(0x79);a.st_a('cpu_actual_f')
        a.ld_a('cpu_mem');a.st_a('cpu_actual_m')
        a.call('cpu_compare180');a.jp(p+'_ok180',0xca)
        a.absop(0x2a,'cpu_bad180');a.emit(0x23);a.absop(0x22,'cpu_bad180')
        a.emit(0x7c,0xb7);a.jp(p+'_ok180',0xc2)
        a.emit(0x7d,0xfe,1);a.jp(p+'_ok180',0xc2)
        a.hl('cpu_row');a.de('cpu_first');a.emit(0x01,10,0,0xed,0xb0)
        a.label(p+'_ok180')
        a.call('cpu_compare80');a.jp(p+'_ok80',0xca)
        a.absop(0x2a,'cpu_bad80');a.emit(0x23);a.absop(0x22,'cpu_bad80')
        a.label(p+'_ok80')
        a.absop(0x2a,'cpu_left');a.emit(0x2b);a.absop(0x22,'cpu_left');a.emit(0x7c,0xb5);a.jp(p+'_loop',0xc2)
        word_field('cpu_bad180',p+'_summary',summary.index('BAD180=')+7)
        word_field('cpu_bad80',p+'_summary',summary.index('BAD80=')+6)
        log(p+'_summary')
        a.absop(0x2a,'cpu_bad180');a.emit(0x7c,0xb5,0xc8) # no detail if zero
        for source,off in [('a',detail.index('IN_AF=')+6),('f',detail.index('IN_AF=')+9),('m',detail.index(' M=')+3),
                           ('actual_a',detail.index('OUT_AF=')+7),('actual_f',detail.index('OUT_AF=')+10),('actual_m',detail.index(' M=',detail.index('OUT_AF='))+3),
                           ('oa',detail.index('EXP_AF=')+7),('of',detail.index('EXP_AF=')+10),('om',detail.index(' M=',detail.index('EXP_AF='))+3),('of80',detail.index('ALT_F=')+6)]:
            byte_field('cpu_first_'+source,p+'_detail',off)
        log(p+'_detail');a.emit(0xc9)
        line(p+'_summary',summary);line(p+'_detail',detail)

    # Comparators return Z for all documented results equal. No table oracle
    # uses the instruction being tested. Raw flags are retained in first row.
    a.label('cpu_compare180');a.ld_a('cpu_row_of');a.jp('cpu_compare')
    a.label('cpu_compare80');a.ld_a('cpu_row_of80')
    a.label('cpu_compare')
    a.emit(0x47);a.ld_a('cpu_actual_f');a.emit(0xa8,0xe6,MASK,0xc0)
    a.ld_a('cpu_row_oa');a.emit(0x47);a.ld_a('cpu_actual_a');a.emit(0xb8,0xc0)
    a.ld_a('cpu_row_om');a.emit(0x47);a.ld_a('cpu_actual_m');a.emit(0xb8,0xc9)

    a.label('cpu_daa_probe')
    a.emit(0xed,0x57,0xf3,0xf5)
    a.emit(0xaf,0x3d,0x27,0xf5,0xc1)
    a.emit(0xf1);a.jp('cpu_daa_probe_irq_restored',0xe2);a.emit(0xfb)
    a.label('cpu_daa_probe_irq_restored')
    a.emit(0x78);a.st_a('cpu_probe_a')
    a.emit(0x79);a.st_a('cpu_probe_f')
    probe='CPU DEC00_DAA RAW_AF=XX/XX; documented A: Z180=F9 Z80=99 (identity hint, not chip identification)'
    byte_field('cpu_probe_a','cpu_probe_text',probe.index('RAW_AF=')+7)
    byte_field('cpu_probe_f','cpu_probe_text',probe.index('RAW_AF=')+10)
    log('cpu_probe_text');a.emit(0xc9)
    line('cpu_probe_text',probe)

    for label,text in texts:a.label(label);a.bytes(text.encode('ascii'))
    for name in ('cpu_ptr','cpu_left','cpu_bad180','cpu_bad80'):
        a.label(name);a.word(0)
    for prefix in ('cpu_row','cpu_first'):
        a.label(prefix)
        for n in ('a','f','m','oa','of','om','of80'):
            a.label(prefix+'_'+n);a.emit(0)
        if prefix=='cpu_row':
            for n in ('a','f','m'):
                a.label('cpu_actual_'+n);a.emit(0)
        else:
            for n in ('a','f','m'):
                a.label('cpu_first_actual_'+n);a.emit(0)
    for n in ('cpu_mem','cpu_probe_a','cpu_probe_f'):
        a.label(n);a.emit(0)
    for name,vector in rows.items():
        a.label('cpu_'+name+'_table');a.bytes(bytes(x for row in vector for x in row))
    return {'counts':{k:len(v) for k,v in rows.items()},'flags_mask':MASK,'sources':SOURCES,
            'daa_domain':'760 unique AF states reached by valid packed BCD ADC/SBC operands 00..99 and carry 0/1',
            'rotate_domain':'A=00,0F,80; M=00..FF; input carry=M bit0; 768 vectors each'}
