import OpenEXR,numpy as np
def rd_exr(f):
    ch=OpenEXR.File(f).channels(); print(f,list(ch)) if 0 else None
    k=[c for c in ch if c in('RGB','RGBA')]
    if k: return np.array(ch[k[0]].pixels,np.float32)[...,:3][...,::-1].copy()
    return np.stack([np.array(ch[c].pixels,np.float32) for c in 'BGR'],-1)
