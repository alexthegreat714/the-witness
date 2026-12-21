"""Regression tests for distance, pan and the market soundtrack."""
import unittest
import numpy as np

from spatial_ambience import ambience, emitter_gains
from portrait_reel import market_ears
from portrait_route import reel


class ShoreTests(unittest.TestCase):
    def test_water_recedes_then_stops(self):
        path = np.array([[x,0,158,180] for x in range(1660,-2901,-20)])
        for key in ('Foreshore','Hullwash'):
            gain, air = emitter_gains(path,key)
            volume = np.linalg.norm(gain,axis=1)
            self.assertGreater(volume[0],volume[52])
            self.assertGreater(volume[52],0.)
            self.assertTrue(np.all(np.diff(volume)<=0.))
            self.assertTrue(np.all(np.diff(air)>=0.))
            self.assertEqual(volume[-1],0.)

    def test_turn_reverses_stereo(self):
        ears = np.array([[1660,0,158,yaw] for yaw in (90,270)])
        gain,_ = emitter_gains(ears,'Foreshore')
        self.assertGreater(gain[0,0],gain[0,1])
        np.testing.assert_allclose(gain[0],gain[1,::-1])

    def test_market_has_local_life_without_water(self):
        ears = market_ears(reel())
        for key in ('Foreshore','Hullwash','Ford'):
            self.assertFalse(emitter_gains(ears,key)[0].any())
        track = ambience(ears[:108])
        self.assertTrue(np.isfinite(track).all())
        self.assertTrue(0 < np.sqrt(np.mean(track**2)) < .01)

    def test_indoor_exterior_bleed(self):
        inside = np.tile([-823,-132,20158,180],(24,1))
        self.assertFalse(ambience(inside).any())


if __name__=='__main__':
    unittest.main()
