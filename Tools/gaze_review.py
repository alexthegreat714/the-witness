"""Sample the same stall from the side and the front across repeated looks."""
import sys
from types import SimpleNamespace
from tailor_reel import c, marks, camera

marks.clear()
marks.update({
    29:('-314 -100 104 -9 40 0',45),
    69:('-115 58 104 -6 43 0',36),
    102:('117 84 104 -8 119 0',42),
    311:('-115 58 104 -6 43 0',36),
    429:('117 84 104 -8 119 0',42),
})
c.night_route=SimpleNamespace(route=camera)
c.LENGTH=560
c.SAMPLES={f:i for i,f in enumerate([61,80,95,113,121,132,*range(138,307,12),*range(326,426,12),*range(443,555,12)])}
if __name__=='__main__':
    c.main()
