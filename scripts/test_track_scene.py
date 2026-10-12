"""Structural and conservative renderer-branch tests for track export."""
import json
from pathlib import Path
import struct
import unittest

from export_nonvehicle_atlas import contexts_from_rom
from export_track_scene import read_scene, rigid_kind


class TrackSceneTests(unittest.TestCase):
    def test_branch_precedence(self):
        self.assertEqual(rigid_kind(0x10),'yaw')
        self.assertEqual(rigid_kind(0x11),'translation')
        for flags in (0,2,4,8,0x2000,0x14,0x12,0x18,0x2011):
            self.assertIsNone(rigid_kind(flags))

    def test_rom_directory_and_corrupt_bounds(self):
        rom = Path('baseroms/offroad.us.z64')
        if not rom.exists():
            self.skipTest('local ROM required')
        data = rom.read_bytes()
        assets,_,slots = contexts_from_rom(data)
        atlas = json.loads(Path('assets/nonvehicle_atlas_per_obj_test/manifest.json').read_text())
        group = next(g for g in atlas['groups'] if g['context']['key']=='bank_07_world')
        scene = read_scene(data,slots[0],assets[7],group)
        self.assertEqual(len(scene['sections']),81)
        self.assertEqual(len(scene['instances']),4773)
        corrupted = bytearray(data)
        offset = assets[7]['rom_start']+slots[0]['description']-assets[7]['dram_dest']
        struct.pack_into('>I',corrupted,offset+24,0xFFFFFFFF)
        with self.assertRaisesRegex(ValueError,'extent/count'):
            read_scene(corrupted,slots[0],assets[7],group)
        corrupted = bytearray(data)
        struct.pack_into('>I',corrupted,offset+12,0)
        with self.assertRaises(ValueError):
            read_scene(corrupted,slots[0],assets[7],group)


if __name__ == '__main__':
    unittest.main()
