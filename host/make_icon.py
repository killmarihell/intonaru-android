"""Transforma build/icon_bg.ppm + build/icon_fg.ppm (de host/make_icon.c) nos PNGs do icone Android.
Uso (raiz do projeto):  gcc -O1 -std=gnu11 -Icore host/make_icon.c core/*.c -lm -lpthread -o build/make_icon
                        build/make_icon build && python3 host/make_icon.py"""
from PIL import Image
R = 'android/app/src/main/res/mipmap-xxxhdpi/'
bg = Image.open('build/icon_bg.ppm').convert('RGBA')
fg = Image.open('build/icon_fg.ppm').convert('RGBA')
px = fg.load()
for y in range(fg.height):
    for x in range(fg.width):
        r, g, b, _ = px[x, y]
        px[x, y] = (r, g, b, 0 if (r, g, b) == (0, 0, 0) else 255)     # preto puro = transparente
big = lambda im: im.resize((432, 432), Image.NEAREST)                  # 144 x 3: pontos VFD "gordos" e nitidos
bg432, fg432 = big(bg), big(fg)
bg432.convert('RGB').save(R + 'ic_launcher_background.png')
fg432.save(R + 'ic_launcher_foreground.png')
full = bg432.copy(); full.alpha_composite(fg432)
full.resize((192, 192), Image.LANCZOS).convert('RGB').save(R + 'ic_launcher.png')   # icone legado (quadrado)
full.resize((512, 512), Image.NEAREST).convert('RGB').save('build/icon_512.png')    # para olhar / loja
