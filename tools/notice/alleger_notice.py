# Notice : une seule copie de chaque image (les captures se répètent dans les 7 langues) et le texte des pages compressé,
# sans perte ; usage : python alleger_notice.py ENTREE.pdf SORTIE.pdf
import sys, hashlib, pypdf
from pypdf.generic import NameObject
src, out = sys.argv[1], sys.argv[2]
w = pypdf.PdfWriter(clone_from=src)
def cle(o):
    h = hashlib.md5(o._data)
    for k in ("/Width", "/Height", "/BitsPerComponent", "/Filter", "/DecodeParms"):
        h.update(repr(o.get(k)).encode())
    cs = o.get("/ColorSpace")
    if cs is not None:
        cs = cs.get_object()
        if isinstance(cs, pypdf.generic.ArrayObject) and len(cs) > 1 and hasattr(cs[1], "get_object"):
            h.update(cs[0].encode() if isinstance(cs[0], str) else b""); h.update(cs[1].get_object()._data)
        else:
            h.update(repr(cs).encode())
    sm = o.get("/SMask")
    if sm is not None:
        h.update(cle(sm.get_object()).encode())
    return h.hexdigest()
vus, gagne = {}, 0
for p in w.pages:
    p.compress_content_streams(level=9)
    res = p.get("/Resources")
    xo = res.get_object().get("/XObject") if res else None
    if not xo:
        continue
    xo = xo.get_object()
    for nom, ref in list(xo.items()):
        o = ref.get_object()
        if o.get("/Subtype") != "/Image":
            continue
        k = cle(o)
        if k in vus and vus[k].idnum != ref.idnum:
            gagne += len(o._data)
            xo[NameObject(nom)] = vus[k]
        else:
            vus.setdefault(k, ref)
w.compress_identical_objects(remove_duplicates=True, remove_unreferenced=True)
w.write(out)
print("images distinctes", len(vus), "· doublons retirés", round(gagne / 1e6, 1), "Mo")
