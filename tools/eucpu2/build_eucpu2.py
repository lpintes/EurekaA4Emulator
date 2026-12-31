#!/usr/bin/env python3
"""Reproducible EUCPU2 CP/M diagnostic. No MMU, timer, clock or I/O writes."""
from pathlib import Path
import json,hashlib,argparse
from asm import Assembler
from cpu_module import emit_cpu
from raw_module import emit_raw

def build(out):
 a=Assembler(); strings={}; times={}
 def s(n,t): strings[n]=t
 def pr(n): a.de(n);a.call('print')
 def log(n): a.de(n);a.call('log_line')
 def bdos(n): a.emit(0x0e,n);a.call('bdos')
 def file(n): a.de('fcb');bdos(n)
 def ff(err): a.emit(0xfe,255);a.jp(err,0xca)
 def nz(err): a.emit(0xb7);a.jp(err,0xc2)
 def read(p): a.emit(0x01,p,0,0xed,0x78)
 a.absop(0x31,'stack_top')
 # Capture before any console/file service can change DMA direction.
 for i,p in enumerate((50,54,62,63)):
  read(p);a.st_a('entry'+str(i))
 pr('intro');a.call('reserve_log');log('header');a.call('test_state')
 for pass_number in (1,2):
  a.label('run_pass_'+str(pass_number));pr('pass_msg_'+str(pass_number));log('pass_begin_'+str(pass_number))
  for fn in ('cpu','ccf_raw','daa_raw','rtc','timing'):
   pr('msg_'+fn);a.call('test_'+fn)
  log('pass_end_'+str(pass_number));pr('part_done')
 a.label('normal_exit');log('end_record');pr('done');a.jp('exit')
 # Capture specific documented status registers only, never sweep I/O.
 a.label('test_state')
 for i in range(4):
  a.ld_a('entry'+str(i));a.hl('entry_fields'+str(i));a.call('hex2')
 log('entry_record')
 for addr,label in ((2,'boot_hi'),(1,'boot_lo'),(7,'bdos_hi'),(6,'bdos_lo')):
  a.ld_a(addr);a.hl(label);a.call('hex2')
 log('os_record');a.emit(0xc9)
 # Raw calendar snapshot, no status or command register access.
 a.label('snapshot8');a.emit(0xed,0x57,0xf3,0xf5)
 for i in range(8):read(0x90+i);a.st_a('rtc_buf'+str(i))
 a.emit(0xf1);a.jp('snap_return',0xe2);a.emit(0xfb)
 a.label('snap_return');a.emit(0xc9)
 a.label('format_rtc')
 a.emit(0xaf);a.st_a('rtc_range')
 for i,(low,high) in enumerate(((0,100),(0,24),(0,60),(0,60),(1,13),(1,32),(0,100),(0,7))):
  a.ld_a('rtc_buf'+str(i));a.emit(0xfe,low);a.jp('rtc_bad'+str(i),0xda)
  a.emit(0xfe,high);a.jp('rtc_good'+str(i),0xda)
  a.label('rtc_bad'+str(i));a.ld_a('rtc_range');a.emit(0xf6,1<<i);a.st_a('rtc_range')
  a.label('rtc_good'+str(i))
 a.ld_a('rtc_range');a.hl('rtc_range_field');a.call('hex2')
 for i in range(8):
  a.ld_a('rtc_buf'+str(i));a.hl('rtc_field'+str(i));a.call('hex2')
 a.emit(0xc9)
 a.label('test_rtc');log('rtc_begin')
 for i in range(3):
  a.call('snapshot8');a.call('format_rtc');log('rtc_record')
  if i!=2:a.call('delay')
 log('rtc_note');a.emit(0xc9)
 a.label('delay');a.emit(0x16,4)
 a.label('delay_outer');a.emit(0x01,0,0)
 a.label('delay_inner');a.emit(0x0b,0x78,0xb1);a.jr('delay_inner');a.emit(0x15);a.jr('delay_outer');a.emit(0xc9)
 # Finite baselines: no WAIT, RCR, OMCR, refresh or timer changes.
 a.label('test_timing');log('time_begin')
 for p,w in ((50,56),(54,60),(62,255),(63,31)):
  read(p)
  if p==50:a.emit(0xe6,0xfd)
  a.emit(0xfe,w);a.jp('time_skip',0xc2)
 for k in ('cpu','read','write'):
  a.call('measure_'+k);log('time_'+k)
 log('time_note');a.emit(0xc9)
 a.label('time_skip');log('time_skip_text');pr('skip_msg');a.emit(0xc9)
 for k in ('cpu','read','write'):
  a.label('measure_'+k);a.call('snapshot8')
  for i in range(4):a.ld_a('rtc_buf'+str(i));a.st_a('time_start'+str(i))
  a.emit(0x3e,4);a.st_a('outer')
  a.label('body_'+k);a.label('outer_'+k);a.emit(0x01,0,0)
  if k!='cpu':a.hl('test_byte')
  a.label('inner_'+k)
  if k=='cpu':a.emit(0,0)
  elif k=='read':a.emit(0x7e,0x7e)
  else:a.emit(0x77,0x77)
  a.emit(0x0b,0x78,0xb1);a.jr('inner_'+k)
  a.ld_a('outer');a.emit(0x3d);a.st_a('outer');a.jr('outer_'+k)
  a.label('body_end_'+k);a.call('snapshot8')
  for kind in ('start','end'):
   for i in range(4):
    a.ld_a(('time_start' if kind=='start' else 'rtc_buf')+str(i));a.hl('time_'+k+'_'+kind+str(i));a.call('hex2')
  a.emit(0xc9);times[k]={'begin':a.labels['body_'+k],'end':a.labels['body_end_'+k],'iterations':4*65536}
 # First unused 8.3 file, never overwrite an existing report.
 a.label('reserve_log');a.de('scratch');bdos(26);a.call('clear_fcb');file(17);a.emit(0xfe,255);a.jp('make_log',0xca)
 # SEARCH FIRST examines existing exact names without CLOSE or directory writes.
 a.ld_a('fcb_digit1');a.emit(0x3c,0xfe,ord(':'));a.jp('next_low',0xc2)
 a.emit(0x3e,ord('0'));a.st_a('fcb_digit1');a.ld_a('fcb_digit0');a.emit(0x3c,0xfe,ord(':'));a.jp('err_full',0xca);a.st_a('fcb_digit0');a.jp('reserve_log')
 a.label('next_low');a.st_a('fcb_digit1');a.jp('reserve_log')
 a.label('make_log');a.call('clear_fcb');file(22);ff('err_make');file(16);ff('err_close')
 a.ld_a('fcb_digit0');a.st_a('filename0');a.ld_a('fcb_digit1');a.st_a('filename1');pr('filename_msg');a.emit(0xc9)
 a.label('clear_fcb');a.hl('fcb_tail');a.emit(0x06,24,0xaf)
 a.label('clear_fcb_loop');a.emit(0x77,0x23);a.jr('clear_fcb_loop',0x10);a.emit(0xc9)
 # All records are 128-byte ASCII lines. Close every checkpoint.
 # Preserve all general registers for test modules; no recursive disk error logs.
 a.label('log_line');a.emit(0xf5,0xc5,0xd5,0xe5,0xdd,0xe5,0xfd,0xe5)
 a.hl('record_buf');a.emit(0x06,126)
 a.label('copy_text');a.emit(0x1a,0xfe,ord('$'));a.jp('pad_record',0xca);a.emit(0xfe,13);a.jp('pad_record',0xca);a.emit(0xfe,10);a.jp('pad_record',0xca);a.emit(0x77,0x23,0x13);a.jr('copy_text',0x10);a.jp('record_ready')
 a.label('pad_record');a.emit(0x3e,32)
 a.label('pad_loop');a.emit(0x77,0x23);a.jr('pad_loop',0x10)
 a.label('record_ready');a.emit(0x36,13,0x23,0x36,10)
 # Own append index, public CP/M random write. No rescanning prior log data.
 a.ld_a('log_record_hi');a.emit(0xfe,4);a.jp('err_limit',0xd2)
 a.call('clear_fcb');file(15);ff('err_open')
 a.ld_a('log_record');a.st_a('fcb_random0')
 a.ld_a('log_record_hi');a.st_a('fcb_random1')
 a.emit(0xaf);a.st_a('fcb_random2')
 a.de('record_buf');bdos(26);file(34);nz('err_write');file(16);ff('err_close')
 a.absop(0x2a,'log_record');a.emit(0x23);a.absop(0x22,'log_record')
 a.emit(0xfd,0xe1,0xdd,0xe1,0xe1,0xd1,0xc1,0xf1,0xc9)
 a.label('print');bdos(9);a.emit(0xc9)
 a.label('bdos');a.emit(0xcd,5,0,0xc9)
 a.label('hex2');a.emit(0xf5,0x0f,0x0f,0x0f,0x0f,0xe6,15);a.call('nibble');a.emit(0x77,0x23,0xf1,0xe6,15);a.call('nibble');a.emit(0x77,0xc9)
 a.label('nibble');a.emit(0xc6,48,0xfe,58);a.jp('nibble_end',0xda);a.emit(0xc6,7)
 a.label('nibble_end');a.emit(0xc9)
 for lab,txt in [('err_make','nelze vytvorit soubor'),('err_open','nelze otevrit protokol'),('err_read','chyba cteni protokolu'),('err_write','chyba zapisu protokolu'),('err_close','chyba uzavreni protokolu'),('err_limit','protokol dosahl limitu 1024 radku'),('err_full','vsech 100 nazvu protokolu je obsazeno')]:
  a.label(lab);a.st_a('error_code');a.hl('error_field');a.ld_a('error_code');a.call('hex2');pr(lab+'_msg');pr('raw_error');a.jp('exit');s(lab+'_msg','\r\nCHYBA: '+txt+'. Poslete dosavadni protokol.\r\n$')
 a.label('exit');a.de(0x80);bdos(26);bdos(0);a.emit(0xc3,0,0)
 cpu_meta=emit_cpu(a);raw_meta=emit_raw(a)
 s('intro','\r\nEUCPU2 verze 2. Automaticky test procesoru Eureky.\r\nBez testu klavesnice a rozsirene pameti. Nedavejte dalsi povely.\r\n$')
 for k,v in [('cpu','procesoru'),('ccf_raw','podrobneho CCF'),('daa_raw','podrobneho DAA, prosim cekejte'),('rtc','hodin'),('timing','casovani')]:s('msg_'+k,'\r\nZacina test '+v+'.\r\n$')
 for n in (1,2):
  s('pass_msg_'+str(n),'\r\nPruchod '+str(n)+' ze dvou.\r\n$')
  s('pass_begin_'+str(n),'PASS '+str(n)+' BEGIN$')
  s('pass_end_'+str(n),'PASS '+str(n)+' END$')
 s('part_done','\r\nPruchod je hotov, vysledky jsou ulozeny.\r\n$')
 s('done','\r\nEUCPU2 HOTOVO. Oba pruchody skoncily. Protokol je ulozen.\r\n$')
 s('skip_msg','\r\nCasovani vynechano: odlisne nastaveni procesoru.\r\n$')
 s('header','EUCPU2 V2 2026-11-11; AUTO TWO PASSES; NO KEYBOARD/EXPANDED RAM TEST; NO APPLICATION OUT; CPU IS NOT CHIP ID.$')
 s('end_record','END EUCPU2 NORMAL EXIT; ALL PREVIOUS RECORDS CLOSED.$')
 s('rtc_begin','RTC BEGIN; RAW BINARY HEX: CS HH MM SS MONTH DAY YEAR DOW. READ 0090 FIRST. NO 0290/0291 ACCESS.$')
 s('rtc_note','RTC END; CLOCK NOT SET. NO ALARM/STOP TEST. SNAPSHOTS DO NOT IDENTIFY CRYSTAL OR ITS DIVIDER.$')
 s('time_begin','TIME BEGIN; BASELINE ONLY. INTERRUPTS ENABLED. THREE FINITE LOOPS; PRIVATE BYTE ONLY.$')
 s('time_note','TIME END; REAL ELAPSED RTC WITH ROM INTERRUPTS. NOT A PRECISE CPU CLOCK OR WAIT-PIN MEASUREMENT.$')
 s('time_skip_text','TIME SKIP: REQUIRE DCNTL&FD=38 RCR=3C OMCR=FF ICR=1F. NO REGISTER WAS CHANGED.$')
 for n,t in strings.items():a.label(n);a.bytes(t.encode('ascii'))
 a.label('filename_msg');a.bytes(b'Protokol: ECPU');a.label('filename0');a.emit(48);a.label('filename1');a.emit(48);a.bytes(b'.TXT\r\n$')
 a.label('raw_error');a.bytes(b'Diagnosticky kod hex: ');a.label('error_field');a.bytes(b'XX\r\n$')
 a.label('entry_record');a.bytes(b'ENTRY HEX: ')
 for i,n in enumerate(('DCNTL','RCR','OMCR','ICR')):
  a.bytes((n+'=').encode());a.label('entry_fields'+str(i));a.bytes(b'XX ')
 a.bytes(b'$')
 a.label('os_record');a.bytes(b'ENTRY VECTORS WBOOT=');a.label('boot_hi');a.bytes(b'XX');a.label('boot_lo');a.bytes(b'XX BDOS=');a.label('bdos_hi');a.bytes(b'XX');a.label('bdos_lo');a.bytes(b'XX; ADDRESS SIGNATURE ONLY$')
 a.label('rtc_record');a.bytes(b'RTC HEX ')
 for i in range(8):a.label('rtc_field'+str(i));a.bytes(b'XX ')
 a.bytes(b'RANGE_MASK=');a.label('rtc_range_field');a.bytes(b'XX$')
 for k in ('cpu','read','write'):
  a.label('time_'+k);a.bytes(('TIME '+k.upper()+' LOOP=4x65536 ').encode())
  for kind in ('start','end'):
   a.bytes((kind.upper()+'[CS HH MM SS]=').encode())
   for i in range(4):a.label('time_'+k+'_'+kind+str(i));a.bytes(b'XX ')
  a.bytes(b'$')
 a.label('fcb');a.emit(0);a.bytes(b'ECPU');a.label('fcb_digit0');a.emit(48);a.label('fcb_digit1');a.emit(48);a.bytes(b'  TXT');a.label('fcb_tail');a.bytes(bytes(21));a.label('fcb_random0');a.emit(0);a.label('fcb_random1');a.emit(0);a.label('fcb_random2');a.emit(0)
 for n in [*[f'entry{i}' for i in range(4)],'outer','test_byte','error_code','rtc_range']:
  a.label(n);a.emit(0)
 a.label('log_record');a.emit(0);a.label('log_record_hi');a.emit(0)
 a.label('os_value');a.emit(0);a.label('os_value_hi');a.emit(0)
 a.label('rtc_buf')
 for i in range(8):a.label('rtc_buf'+str(i));a.emit(0)
 for i in range(4):a.label('time_start'+str(i));a.emit(0)
 for n in ('record_buf','scratch'):a.label(n);a.bytes(bytes(128))
 a.label('stack_guard');a.bytes(bytes([0xa5])*32);a.bytes(bytes(1024));a.label('stack_top')
 binary=a.finish();out.mkdir(parents=True,exist_ok=True);(out/'EUCPU2.COM').write_bytes(binary)
 manifest={'program':'EUCPU2','version':2,'size':len(binary),'sha256':hashlib.sha256(binary).hexdigest(),'labels':a.labels,'timing':times,'expanded_ram_tests':False,'application_out':False,'cpu':cpu_meta,'raw':raw_meta,'passes':2,'log_prefix':'ECPU','log_limit_records':1024,'logger':'BDOS17 exact existence; BDOS34 random append; CLOSE every128B record','keyboard_test':False}
 (out/'EUCPU2-map.json').write_text(json.dumps(manifest,indent=2)+'\n');return manifest
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('--out',type=Path,default=Path(__file__).resolve().parent.parent/'dist');args=ap.parse_args();m=build(args.out);print(m['size'],m['sha256'])
