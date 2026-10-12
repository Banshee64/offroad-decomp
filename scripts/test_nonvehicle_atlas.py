#!/usr/bin/env python3
"""Fail-closed regression tests using a real companion-prop record."""
import json
from pathlib import Path
import struct
import unittest

from export_nonvehicle_atlas import contexts_from_rom, face_data


class ResourceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        rom = Path('baseroms/offroad.us.z64')
        if not rom.exists():
            raise unittest.SkipTest('local ROM required')
        cls.rom = rom.read_bytes()
        cls.assets, cls.contexts, cls.slots = contexts_from_rom(cls.rom)
        cls.ctx = next(c for c in cls.contexts if c['key'] == 'bank_00_props')
        cls.asset = cls.assets[0]
        cls.data = cls.rom[cls.asset['rom_start']:cls.asset['rom_end']]
        manifest = json.loads(Path('assets/nonvehicle_obj_test/manifest.json').read_text())
        cls.rec = next(a for a in manifest['assets'] if a['asset'] == '00')['candidates'][0]
        cls.fo = cls.rec['face_pointer']-cls.asset['dram_dest']

    def test_selection_and_shared_companion(self):
        self.assertEqual([s['main_bank'] for s in self.slots],[7,0x27,0x15,0x1A,0x1C,0x25,0x12,0x1F,0x22])
        self.assertEqual(self.ctx['slots'],[0,6])
        self.assertEqual(len(self.contexts),15)

    def test_real_record(self):
        vertices,faces,normals,raw,dot = face_data(self.data,self.asset,self.rec,self.ctx)
        self.assertEqual(len(vertices),self.rec['vertex_count'])
        self.assertEqual(len(faces),len(normals))
        self.assertGreater(dot,0.99)

    def test_bad_palette_selector(self):
        data = bytearray(self.data)
        data[self.fo+1] = 255
        with self.assertRaisesRegex(ValueError,'palette_selector_outside_table'):
            face_data(data,self.asset,self.rec,self.ctx)

    def test_bad_palette_offset(self):
        data = bytearray(self.data)
        selector = data[self.fo+1]
        struct.pack_into('>I',data,self.ctx['table']-self.asset['dram_dest']+selector*4,0x7FFFFFFF)
        with self.assertRaisesRegex(ValueError,'palette_outside_palette_region'):
            face_data(data,self.asset,self.rec,self.ctx)

    def test_bad_image_row(self):
        data = bytearray(self.data)
        struct.pack_into('>H',data,self.fo+14,0xFFFF)
        with self.assertRaisesRegex(ValueError,'image_rows_outside_image_region'):
            face_data(data,self.asset,self.rec,self.ctx)

    def test_bad_normal_index(self):
        data = bytearray(self.data)
        struct.pack_into('>H',data,self.fo+12,0xFFFF)
        with self.assertRaisesRegex(ValueError,'normal_outside_normal_region'):
            face_data(data,self.asset,self.rec,self.ctx)

    def test_zero_normal(self):
        data = bytearray(self.data)
        index = struct.unpack_from('>H',data,self.fo+12)[0]
        offset = self.rec['vertex_pointer']-self.asset['dram_dest']+self.rec['vertex_count']*12+index*4
        data[offset:offset+4] = bytes(4)
        with self.assertRaisesRegex(ValueError,'zero_source_normal'):
            face_data(data,self.asset,self.rec,self.ctx)

    def test_other_geometry_region(self):
        ctx = dict(self.ctx,geometry_end=self.rec['face_pointer'])
        with self.assertRaisesRegex(ValueError,'geometry_outside_binding_region'):
            face_data(self.data,self.asset,self.rec,ctx)

    def test_shared_earlier_face_array(self):
        context = next(c for c in self.contexts if c['key']=='bank_27_world')
        asset = self.assets[0x27]
        payload = self.rom[asset['rom_start']:asset['rom_end']]
        manifest = json.loads(Path('assets/nonvehicle_obj_test/manifest.json').read_text())
        records = next(a for a in manifest['assets'] if a['asset']=='27')['candidates']
        shared = [r for r in records if r['face_pointer'] < r['vertex_pointer']]
        self.assertEqual(len(shared),8)
        for rec in shared:
            _,faces,normals,_,dot = face_data(payload,asset,rec,context)
            self.assertEqual(len(faces),len(normals))
            self.assertGreater(dot,0.999)


if __name__ == '__main__':
    unittest.main()
