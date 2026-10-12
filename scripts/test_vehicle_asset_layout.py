"""Malformed/synthetic group tables, independent of proprietary ROM fixtures."""
import struct
import unittest

from validate_vehicle_asset_layout import inspect_indirect_face_table


class GroupTableTests(unittest.TestCase):
    def fixture(self):
        # A root with two leaves, one of which is wheel slot 2.
        payload = bytearray(3 * 28 + 27 * 4)
        struct.pack_into(">I", payload, 24, (1 << 16) | 2)
        struct.pack_into(">h", payload, 28, -3)
        struct.pack_into(">I", payload, 84 + 4 * 26, 0x80100000)
        asset = {"dram_dest": 0x80100000, "size": len(payload)}
        return payload, asset

    def inspect(self, payload, asset, count=3):
        return inspect_indirect_face_table(payload, asset, 0x80100054, count)

    def test_sparse_table_and_marker(self):
        payload, asset = self.fixture()
        result = self.inspect(payload, asset)
        self.assertTrue(result["valid"])
        self.assertEqual(result["groups"][0]["table_slot"], 26)
        self.assertEqual(result["groups"][0]["child_links"], [(1, 2), (0, 0), (0, 0)])
        self.assertEqual(result["groups"][0]["wheel_markers"], [{"node": 1, "wheel_slot": 2}])

    def test_bad_topology(self):
        for links in ((3 << 16) | 2, (1 << 16) | 1, 1 << 16, 0):
            with self.subTest(links=links):
                payload, asset = self.fixture()
                struct.pack_into(">I", payload, 24, links)
                self.assertFalse(self.inspect(payload, asset)["valid"])

    def test_cycle(self):
        payload, asset = self.fixture()
        struct.pack_into(">I", payload, 28 + 24, 1)
        self.assertFalse(self.inspect(payload, asset)["valid"])

    def test_bad_pointer(self):
        for pointer in (0x800FFFFC, 0x80100055, 0x80100004, 0xFFFFFFFF):
            with self.subTest(pointer=pointer):
                payload, asset = self.fixture()
                struct.pack_into(">I", payload, 84 + 4 * 26, pointer)
                self.assertFalse(self.inspect(payload, asset)["valid"])

    def test_duplicate_boundary(self):
        payload, asset = self.fixture()
        struct.pack_into(">I", payload, 84, 0x80100000)
        self.assertFalse(self.inspect(payload, asset)["valid"])

    def test_truncated_table(self):
        payload, asset = self.fixture()
        self.assertFalse(self.inspect(payload[:-1], asset)["valid"])

    def test_count_mismatch(self):
        payload, asset = self.fixture()
        self.assertFalse(self.inspect(payload, asset, 4)["valid"])


if __name__ == "__main__":
    unittest.main()
