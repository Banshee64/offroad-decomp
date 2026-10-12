"""Check source texel preservation under the OBJ crop conversion."""
import unittest

from export_vehicle_lod0_obj import crop_uv


class CropUvTests(unittest.TestCase):
    def test_pixel_centers_round_trip(self):
        for width, height in ((1, 1), (1, 32), (71, 32), (256, 115)):
            crop = dict(left=0, top=7, right=width - 1, bottom=height + 6)
            for s in range(width):
                for t in range(7, height + 7):
                    u, v = crop_uv(s, t, crop)
                    self.assertAlmostEqual(s, u * width - 0.5)
                    self.assertAlmostEqual(t, (1 - v) * height - 0.5 + 7)

    def test_offset_crop(self):
        crop = dict(left=198, top=5, right=241, bottom=46)
        self.assertEqual(crop_uv(198, 5, crop), (0.5 / 44, 1 - 0.5 / 42))

    def test_outside_crop_rejected(self):
        with self.assertRaises(ValueError):
            crop_uv(2, 0, dict(left=0, top=0, right=1, bottom=1))


if __name__ == '__main__':
    unittest.main()
