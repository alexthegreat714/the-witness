"""Bake a constrained two-hand net grip, in cm, for the two shore workers.

Run with desktop Python to rebuild their three linked mesh sections. The work
poses are fitted before the common two-harmonic projection, so the rope follows
the same contact point for every phase and blend weight, including pauses.
"""
from math import cos, sin, pi, tau, sqrt
from galilee_model import plus, cross, unit, patch
from harbor_people import sub, scale, mix

WORKERS=(3,6)
PADS=(1347,1035)  # Distal index and thumb in both MPFB forearm cuts.
ROWS,COLS,SIDES=11,8,5
NET_VERTICES=(4+2*(ROWS+1)*(COLS+1))*(SIDES+1)

def solve(style,sign,shoulder,a):
    """Alternate the pull and slack hands without changing forearm length."""
    high=sign if style==6 else -sign
    h=a+high*.69
    lift=sin(h-.52)
    # One man draws the catch in to his apron, the other works higher,
    # checking a loop. Torso lean and elbow swivel carry most of the effort.
    goal=(38.7+4.3*sin(h)+1.2*cos(a+style),
          sign*(16.5+3.4*cos(h)+1.4*sin(a)),
          (108.5 if style==6 else 104.)+6.6*lift+high*4.1+1.7*cos(2*h))
    axis=unit(sub(goal,shoulder))
    reach=min(53.4,max(18.,sqrt(sum(k*k for k in sub(goal,shoulder)))))
    upper,radius=29.4,25.25
    along=(upper**2-radius**2+reach**2)/(2*reach)
    pole=unit(cross(axis,cross((-.85,sign*.47,-1.42),axis)))
    elbow=plus(plus(shoulder,scale(axis,along)),scale(pole,sqrt(upper*upper-along*along)))
    return elbow,plus(shoulder,scale(axis,reach))

def grip(sign,a):
    # Keep the pinch closed, allowing the lower fingers to tighten in sequence.
    beat=a+sign*.53
    return (1.032+.017*sin(beat),.93+.082*sin(beat-.3),.98+.077*sin(beat-.46),
            1.+.053*sin(beat-.62),.705+.009*sin(beat))

def palm(fwd,sign,a):
    # The axis is the metacarpal centreline, not the dangling line of twine.
    return unit(plus(fwd,(.01,-sign*(.117+.02*sin(a)), -.074+.039*cos(a))))

def weave(section,tips,a):
    """Shared nodes, unbroken tubes and contact rings in the same local frame."""
    # Short leaders carry the net forward and clear the curled lower fingers
    # before the twine turns down under gravity. Avoid two coincident cords.
    knots=[tip[1] for tip in tips]
    def at(i,j):
        u,v=i/COLS,j/ROWS
        arch=sin(pi*u)
        slack=sin(pi*v)
        # Keep a taut, short lead from the pinch to the first tie. The body
        # hangs lower in the middle, swinging slightly behind the hauling hand.
        base=mix(knots[0],knots[1],u)
        return plus(base,(arch*(.8+.61*sin(3*v+a-.74))+v*(2.4+1.5*sin(a-1.1)),
                          (u-.5)*9.3*v+slack*1.4*cos(a-.45),
                          -52.*v-(5.6+.89*sin(a-.83))*arch-.45*slack*cos(tau*u)))
    def strand(path,radius,pole,dye):
        # Choose a consistent reference axis for each thread. Rotating frames
        # that switch poles across poses collapse when projected into UVs.
        n=len(path)-1
        def ring(u,v):
            i=round(n*v)
            axis=unit(sub(path[min(i+1,n)],path[max(i-1,0)]))
            left=unit(cross(axis,pole))
            up=cross(axis,left)
            angle=u*tau
            return plus(path[i],plus(scale(left,radius*cos(angle)),scale(up,radius*sin(angle))))
        patch(section,SIDES,n,ring,dye,(.11,.93))
    grid=[[at(i,j) for i in range(COLS+1)] for j in range(ROWS+1)]
    for tip in tips:
        strand(tip,.282,(0,0,1),(.245,.153,.079))
    for i in range(COLS+1):
        strand([row[i] for row in grid],.285 if i in (0,COLS) else .146,(1,0,0),(.22,.138,.068))
    for j,row in enumerate(grid):
        strand(row,.275 if j==0 else .154,(1,0,0),(.245,.153,.079))

if __name__=='__main__':
    import villagers,people_maps
    villagers.bake(wardrobe=True,only=WORKERS)
    for style in WORKERS:
        people_maps.tunic(style)
    people_maps.verify()
