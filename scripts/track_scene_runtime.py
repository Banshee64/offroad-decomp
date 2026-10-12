"""Retail MIPS checks for level object records and the actual phase lookup."""
import struct

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, UC_HOOK_CODE
from unicorn import mips_const as r


class RetailScene:
    def __init__(self, rom):
        self.mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.mu.mem_map(0, 0x800000)
        self.write(0x80000000, rom[0xC00:0x90C00])
        self.object = 0x807D0000
        self.stack = 0x807FC000
        self.stop = 0x807FF000
        self.phases = {}

    def write(self, address, data):
        self.mu.mem_write(address & 0x1FFFFFFF, bytes(data))

    def put(self, address, *values):
        self.write(address, struct.pack('>'+'I'*len(values), *values))

    def reg(self, number, value=None):
        key = getattr(r, f'UC_MIPS_REG_{number}')
        if value is not None:
            self.mu.reg_write(key, value)
        return self.mu.reg_read(key) & 0xFFFFFFFF

    def call(self, address, a0, a1=0, limit=1000000):
        self.reg(4,a0); self.reg(5,a1); self.reg(29,self.stack); self.reg(31,self.stop)
        self.mu.emu_start(address,self.stop,count=limit)
        if self.mu.reg_read(r.UC_MIPS_REG_PC) != self.stop:
            raise ValueError('retail call did not return')

    def validate(self, scene, payload, base, context):
        self.write(base,payload)
        self.put(0x8012C200,context['table'])
        self.put(0x80090430,context['palette'])
        self.put(0x801001D8,context['image'])
        self.put(0x80082780,1)  # Include all persistent entries, regardless of saved state.
        self.put(0x8007F964,0)  # Include all section entries for this structural audit.
        captured = []
        def hook(uc,address,size,user):
            if address == 0x80044510:
                # Supply one reusable free-list object; execute the actual allocator.
                self.write(self.object,bytes(0x60))
                self.put(0x8007F834,self.object)
            elif address == 0x80044A50:
                captured.append(struct.unpack('>24I',bytes(uc.mem_read(self.object & 0x1FFFFFFF,96))))
                uc.reg_write(r.UC_MIPS_REG_PC,self.reg(31))
            elif address in (0x80049620,0x80028460):
                uc.reg_write(r.UC_MIPS_REG_PC,self.reg(31))
        handle = self.mu.hook_add(UC_HOOK_CODE,hook)
        try:
            for section in scene['sections']:
                self.call(0x800493CC,section['block_address'],section['id'])
            self.call(0x80049210,scene['header'][4])
        finally:
            self.mu.hook_del(handle)
        assert len(captured) == len(scene['instances'])
        for actual, expected in zip(captured,scene['instances']):
            raw = expected['source_words']
            assert actual[21] == raw[1]
            assert actual[5] == raw[0] & 0xDCFFFFFF
            assert actual[12:18] == (*raw[5:8],0,raw[8],0)
            assert actual[18:21] == (context['table'],context['palette'],context['image'])
        return len(captured)

    def phase(self, word):
        if word not in self.phases:
            self.call(0x8004239C,word,self.object)
            sine = struct.unpack('>f',struct.pack('>I',self.mu.reg_read(r.UC_MIPS_REG_F0)&0xFFFFFFFF))[0]
            cosine = struct.unpack('>f',bytes(self.mu.mem_read(self.object & 0x1FFFFFFF,4)))[0]
            self.phases[word] = sine,cosine
        return self.phases[word]

    def validate_yaw(self, word):
        sine,cosine = self.phase(word)
        # Run the real yaw branch with an identity camera basis and stop before
        # camera-relative translation. This validates axis order and signs.
        camera = self.object+0x200
        self.write(camera,bytes(0x60))
        for offset in (0xC,0x20,0x34):
            self.write(camera+offset,struct.pack('>f',1.0))
        self.put(0x80100100,camera)
        self.put(self.object+0x14,0x10)
        self.put(self.object+0x40,word)
        self.reg(20,self.object); self.reg(29,self.stack)
        self.mu.emu_start(0x800120D4,0x80012744,count=1000)
        assert self.mu.reg_read(r.UC_MIPS_REG_PC) == 0x80012744
        basis = []
        for address in (0x80103BB8,0x80103BC8,0x80103BD8):
            basis.extend(struct.unpack('>3f',bytes(self.mu.mem_read(address & 0x1FFFFFFF,12))))
        expected = (cosine,0,sine,0,1,0,-sine,0,cosine)
        assert max(abs(a-b) for a,b in zip(basis,expected)) < 1e-7
        return sine,cosine
