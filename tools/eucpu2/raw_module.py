"""Small actual-output probes. DAA domain is A times N/H/C, not all AF states."""

F_SEQUENCE = (0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13)


def emit_raw(a):
    texts = []

    def text(label, value):
        assert len(value) <= 126, (label, len(value))
        texts.append((label, value + '$'))

    def log(label):
        a.de(label); a.call('log_line')

    def save_iff():
        a.emit(0xed, 0x57, 0xf3, 0xf5)  # LD A,I / DI / PUSH AF

    def restore_iff(label):
        a.emit(0xf1); a.jp(label, 0xe2); a.emit(0xfb)
        a.label(label)

    def actual_field(label, offset):
        # BC retains the captured A/F. hex2 changes only AF/HL.
        a.emit(0x78); a.hl(label); a.de(offset); a.emit(0x19); a.call('hex2')
        a.emit(0x79); a.hl(label); a.de(offset + 3); a.emit(0x19); a.call('hex2')

    a.label('test_ccf_raw'); log('ccf_raw_begin')
    ccf_inputs = []
    for av in (0x00, 0xff):
        for index, nhc in enumerate(F_SEQUENCE):
            flags = nhc | (0xc4 if av else 0)
            ccf_inputs.append([av, flags])
            label = f'ccf_raw_{av:02x}_{index}'
            expected180 = (flags & 0xc4) | ((flags & 1) ^ 1)
            expected80 = expected180 | ((flags & 1) << 4)
            line = (f'CCF RAW IN_AF={av:02X}/{flags:02X} OUT_AF=XX/XX '
                    f'EXP180_F={expected180:02X} EXP80_F={expected80:02X} MASK=D7')
            save_iff()
            a.emit(0x01, flags, av, 0xc5, 0xf1)  # BC=inputAF, PUSH BC / POP AF
            a.label(label + '_opcode'); a.emit(0x3f, 0xf5, 0xc1)
            restore_iff(label + '_irq_restored')
            actual_field(label, line.index('OUT_AF=') + 7)
            log(label); text(label, line)
    log('ccf_raw_end'); a.emit(0xc9)
    text('ccf_raw_begin', 'CCF RAW BEGIN; N=16; A=00/FF; H,N,C VARIED; CAPTURE BEFORE RESTORING IRQ; OUTPUT F IS UNMASKED')
    text('ccf_raw_end', 'CCF RAW END; N=16')

    a.label('test_daa_raw'); log('daa_raw_begin')
    a.emit(0xaf); a.st_a('daa_input_a')
    a.label('daa_raw_loop')
    a.ld_a('daa_input_a'); a.hl('daa_raw_record'); a.de(7); a.emit(0x19); a.call('hex2')
    raw_line = 'DAA8 A=XX AF=' + ','.join(['XXXX'] * 8)
    for index, flags in enumerate(F_SEQUENCE):
        save_iff()
        a.ld_a('daa_input_a'); a.emit(0x47, 0x0e, flags, 0xc5, 0xf1)
        a.label(f'daa_raw_opcode_{index}'); a.emit(0x27, 0xf5, 0xc1)
        restore_iff(f'daa_raw_irq_restored_{index}')
        offset = raw_line.index('AF=') + 3 + index * 5
        a.emit(0x78); a.hl('daa_raw_record'); a.de(offset); a.emit(0x19); a.call('hex2')
        a.emit(0x79); a.hl('daa_raw_record'); a.de(offset + 2); a.emit(0x19); a.call('hex2')
    log('daa_raw_record')
    a.ld_a('daa_input_a'); a.emit(0x3c); a.st_a('daa_input_a')
    a.jp('daa_raw_done', 0xca)
    a.emit(0xe6, 0x3f); a.jp('daa_raw_loop', 0xc2)
    a.de('daa_progress'); a.call('print'); a.jp('daa_raw_loop')
    a.label('daa_raw_done'); log('daa_raw_end'); a.emit(0xc9)
    text('daa_raw_begin', 'DAA RAW BEGIN; FSEQ=00,01,02,03,10,11,12,13; N=2048; RAW FLAGS; NO INVALID-BCD ORACLE')
    text('daa_raw_end', 'DAA RAW END; N=2048; ROWS=256')
    text('daa_raw_record', raw_line)
    a.label('daa_progress'); a.bytes(b'Cast DAA je ulozena, test pokracuje.\r\n$')
    for label, value in texts:
        a.label(label); a.bytes(value.encode('ascii'))
    a.label('daa_input_a'); a.emit(0)
    return {
        'ccf_count': len(ccf_inputs),
        'ccf_inputs_af': ccf_inputs,
        'daa_count': 2048,
        'daa_a_values': 256,
        'daa_flags_sequence': list(F_SEQUENCE),
        'daa_row_format': 'DAA8 A=XX AF=XXXX,XXXX,XXXX,XXXX,XXXX,XXXX,XXXX,XXXX',
        'daa_rows_per_pass': 256,
        'raw_flags_mask': 255,
        'irq_policy': 'preserve IFF2; DI only around exact AF setup, opcode and result capture; restored before BDOS',
    }
