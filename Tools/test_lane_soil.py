"""Regression checks on the unique market bake and its installed dependencies."""
import hashlib

import cv2
import numpy as np

from lane_soil import ROOT, OUT, X0, Y0, H, W


def test_lane_soil():
    cv2.setNumThreads(1)
    ue = ROOT/'Unreal/Content/FirstCatch'
    material = (ue/'Verge/Surfaces/M_VergeSoil.uasset').read_bytes()
    # Previously this whole span was sampling one column of shore wear.
    strip = np.s_[-Y0-125:-Y0+125, -X0-6100:-X0-780]
    for channel in ('Color', 'Rough', 'Normal'):
        key = 'Lane'+channel
        png = OUT/(key+'.png')
        asset = (ue/'MarketRoad/Maps'/(key+'.uasset')).read_bytes()
        assert key.encode() in material, 'material missing '+key
        assert hashlib.md5(png.read_bytes()).hexdigest().encode() in asset.lower(), 'stale '+key
        data = cv2.imread(str(png),cv2.IMREAD_COLOR)
        assert data.shape == (H,W,3)
        # Test longitudinal signal in every 2.5 m span, excluding changes across the road.
        sample = data[strip][:,:,2].astype('f')
        rms = min(sample[:,i:i+250].std(axis=1).mean() for i in range(0,sample.shape[1]-249,125))
        assert rms > 2, (key, 'flat span', rms)
        # Reject phase-locked repeats at the old detail tile lengths.
        fine = sample-cv2.GaussianBlur(sample,(33,33),7)
        fine /= fine.std()
        peaks = [float((fine[:,p:]*fine[:,:-p]).mean()) for p in (64,65,161,233,322,466)]
        assert max(map(abs,peaks)) < .12, (key, peaks)
        print(key, 'minimum longitudinal contrast %.2f, largest tile correlation %.3f' %
              (rms, max(map(abs,peaks))))
        if channel=='Normal':
            normals = data[strip].astype('f')/127.5-1.
            assert np.max(abs(np.linalg.norm(normals,axis=2)-1)) < .008
            assert normals[:,:,0].min() > 0.
    print('PASS market road texture coverage, relief, repeat checks and Unreal imports')


if __name__=='__main__':
    test_lane_soil()
