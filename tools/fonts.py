# 화면에 나오는 글자만 남겨 글꼴을 줄인다 (fontTools, brotli 필요)
# 사용: python tools/fonts.py bagel원본폴더 plex원본폴더   (@fontsource 패키지의 files 폴더)
import sys, os, glob, re
from fontTools import subset, merge
from fontTools.ttLib import TTFont
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); os.makedirs(root + '/fonts', exist_ok=True)
text = ''.join(open(f, encoding='utf8').read() for f in [root + '/index.html'] + [f for f in glob.glob(root + '/src/*.js') if 'wasm' not in f]) + ''.join(map(chr, range(32, 127)))
chars = {c for c in text if ord(c) >= 32}
def make(src, name, weight, out, newname=None): # 원본 이름이 예약된 글꼴은 줄인 판에 다른 이름을 붙인다
    tmp = []
    for part in ('korean', 'latin'):
        f = TTFont(f'{src}/{name}-{part}-{weight}-normal.woff2'); o = subset.Options(); o.layout_features = ['kern', 'liga', 'tnum']; s = subset.Subsetter(o); have = set(f.getBestCmap()); s.populate(text=''.join(c for c in chars if ord(c) in have and (part == 'latin' or ord(c) > 126))); s.subset(f); f.flavor = None; p = f'/tmp/_{name}_{part}_{weight}.ttf'; f.save(p); tmp.append(p)
    m = merge.Merger().merge(tmp); ('CFF ' in m) and newname and setattr(m['CFF '].cff, 'fontNames', [newname]); [setattr(n, 'string', newname) or None for n in m['name'].names if newname and n.nameID in (1, 3, 4, 6, 16)]; m.flavor = 'woff2'; m.save(f'{root}/fonts/{out}.woff2'); miss = [c for c in chars if ord(c) not in m.getBestCmap() and '가' <= c <= '힣']; print(out, os.path.getsize(f'{root}/fonts/{out}.woff2') // 1024, 'KB 빠진 한글', miss)
make(sys.argv[1], 'bagel-fat-one', 400, 'bagel'); make(sys.argv[2], 'ibm-plex-sans-kr', 400, 'body-400', 'SillySans'); make(sys.argv[2], 'ibm-plex-sans-kr', 700, 'body-700', 'SillySans')
