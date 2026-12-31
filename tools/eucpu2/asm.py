"""Minimal checked assembler, adapted from verified EUTEST13 builder."""
class Assembler:
    def __init__(self):
        self.data=bytearray(); self.labels={}; self.fixups=[]; self.relatives=[]
    @property
    def pc(self): return 0x100+len(self.data)
    def label(self,name):
        if name in self.labels: raise ValueError("Duplicate label "+name)
        self.labels[name]=self.pc
    def emit(self,*values):
        if any(not 0<=x<=255 for x in values): raise ValueError(values)
        self.data.extend(values)
    def word(self,value):
        if isinstance(value,str):
            self.fixups.append((len(self.data),value)); self.emit(0,0)
        else: self.emit(value&255,(value>>8)&255)
    def absop(self,opcode,label):
        self.emit(opcode);self.word(label)
    def edabs(self,opcode,label):
        self.emit(0xed,opcode);self.word(label)
    def call(self,label): self.absop(0xcd,label)
    def jp(self,label,opcode=0xc3):self.absop(opcode,label)
    def jr(self,label,opcode=0x20):
        self.emit(opcode);self.relatives.append((len(self.data),label));self.emit(0)
    def de(self,label): self.absop(0x11,label)
    def hl(self,label): self.absop(0x21,label)
    def ld_a(self,label):self.absop(0x3a,label)
    def st_a(self,label):self.absop(0x32,label)
    def bytes(self,b):self.data.extend(b)
    def finish(self):
        for index,label in self.fixups:
            value=self.labels[label]
            self.data[index:index+2]=value.to_bytes(2,'little')
        for index,label in self.relatives:
            delta=self.labels[label]-(0x100+index+1)
            if not -128<=delta<=127:raise ValueError((label,delta))
            self.data[index]=delta&255
        if self.pc>=0xb000:raise ValueError("Program exceeds conservative TPA limit")
        return bytes(self.data)

