"""Market playthrough with time to listen, including changing an offer."""
keys={}
def tap(frame,key):keys[frame]=key
for frame,key in [(12,'P'),(291,'E'),(319,'A'),(349,'D'),(377,'D'),
    (395,'P'),(723,'E'),(744,'D'),(761,'D'),(778,'D'),(805,'E'),(832,'D'),(865,'E'),
    (880,'P'),(916,'E'),(1022,'D'),(1140,'A'),(1156,'E'),
    (1174,'P'),(1226,'E'),(1301,'A'),(1413,'D'),(1424,'E'),
    (1444,'P'),(1527,'E'),(1610,'E'),(1630,'P'),(1798,'E'),
    (1866,'E'),(1898,'A'),(1921,'D'),(2038,'E')]:tap(frame,key)
LENGTH=2067
def route(frame):
    actions=[]
    if frame in keys:actions.append('Input.+key '+keys[frame]+' 1')
    if frame-1 in keys:actions.append('Input.-key '+keys[frame-1])
    return actions
def reel():
    return [('One copper',917,1134),('The salter',1227,1406),('The cook',1528,1609),
            ('The clerk',1799,1865),('The ledger',1916,2034)]
