"""Prepara las letras de japonés y chino para Content/UI/Fonts. Uso: python fuentes.py <letras-futuras> <salida>
Recorta cada letra a los caracteres comunes del idioma (JIS X 0208 o GB 2312) y le pone la misma altura de línea que
Chango y Rubik: así el texto cae en el mismo sitio en todos los idiomas."""
import os
import sys

from fontTools import subset
from fontTools.ttLib import TTFont


def common(codec):  # todo lo que cabe en dos bytes de esa norma, más latín
    out = set(range(0x20, 0x180)) | {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2026, 0x2122}
    for high in range(0xA1, 0xFF):
        for low in range(0xA1, 0xFF):
            try:
                out.add(ord(bytes((high, low)).decode(codec)))
            except UnicodeDecodeError:
                pass
    return out


TITLE, TEXT = (0.995, 0.216), (0.935, 0.25)  # Chango y Rubik
FONTS = (
    ("japones/DelaGothicOne-Regular.ttf", "euc_jp", TITLE),
    ("japones/MPLUSRounded1c-ExtraBold.ttf", "euc_jp", TEXT),
    ("japones/MPLUSRounded1c-Medium.ttf", "euc_jp", TEXT),
    ("chino/NotoSansSC-Black.ttf", "gb2312", TITLE),
    ("chino/NotoSansSC-Bold.ttf", "gb2312", TEXT),
    ("chino/NotoSansSC-Medium.ttf", "gb2312", TEXT),
)
os.makedirs(sys.argv[2], exist_ok=True)
for name, codec, (up, down) in FONTS:
    source = os.path.join(sys.argv[1], name)
    if not os.path.exists(source):
        continue
    font = TTFont(source)
    options = subset.Options(layout_features=["kern", "locl"], hinting=False, name_IDs=["*"], notdef_outline=True)
    cut = subset.Subsetter(options)
    cut.populate(unicodes=common(codec))
    cut.subset(font)
    em, head, os2 = font["head"].unitsPerEm, font["hhea"], font["OS/2"]
    head.ascent = os2.sTypoAscender = os2.usWinAscent = round(up * em)
    os2.usWinDescent = round(down * em)
    head.descent = os2.sTypoDescender = -os2.usWinDescent
    head.lineGap = os2.sTypoLineGap = 0
    target = os.path.join(sys.argv[2], os.path.basename(name))
    font.save(target)
    print(os.path.basename(name), len(font.getBestCmap()), "caracteres,", os.path.getsize(target) // 1024, "KB")
