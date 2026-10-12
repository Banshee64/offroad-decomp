import struct
import tempfile
import unittest
from pathlib import Path
from export_nonvehicle_obj import discover, write_obj


class ExportTests(unittest.TestCase):
    def fixture(self):
        payload = bytearray(160)
        struct.pack_into('>5I', payload, 0, 2, 0x80001020, 0, 0, 0x80001060)
        struct.pack_into('>9f', payload, 32, 0, 0, 0, 1, 0, 0, 0, 1, 1)
        struct.pack_into('>6I', payload, 96, 0x100, 0, 0, 0, 3 << 16, 6)
        return payload, dict(dram_dest=0x80001000, size=len(payload))

    def test_triangle(self):
        data, asset = self.fixture()
        meshes, _ = discover(data, asset)
        self.assertEqual(len(meshes), 1)
        self.assertEqual(meshes[0]['triangles'], [(1, 0, 2)])
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'mesh.obj'
            write_obj(path, meshes[0])
            self.assertIn('v 0 1 -1\n', path.read_text())
            self.assertIn('f 2 1 3\n', path.read_text())

    def test_bad_index_and_nonfinite(self):
        data, asset = self.fixture()
        struct.pack_into('>I', data, 116, 7)
        self.assertFalse(discover(data, asset)[0])
        data, asset = self.fixture()
        struct.pack_into('>f', data, 32, float('nan'))
        self.assertFalse(discover(data, asset)[0])

    def test_bounds(self):
        data, asset = self.fixture()
        struct.pack_into('>I', data, 16, 0x80001098)
        self.assertFalse(discover(data, asset)[0])

    def test_duplicate_records(self):
        data, asset = self.fixture()
        data[128:148] = data[:20]
        meshes, _ = discover(data, asset)
        self.assertEqual(len(meshes), 2)
        self.assertEqual(meshes[0]['sha256'], meshes[1]['sha256'])


if __name__ == '__main__':
    unittest.main()
