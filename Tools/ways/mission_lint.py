"""Catches misspelled pieces, knots, script lines and variables in the mission code. Forge began it; repaired by hand."""
import argparse, json, re, sys
from pathlib import Path
a = argparse.ArgumentParser(); [a.add_argument(f'--{n}', required=True) for n in ('source', 'ink', 'kit')]; a = a.parse_args()
kit = set(json.loads(Path(a.kit).read_text(encoding='utf-8')))
ink = '\n'.join(p.read_text(encoding='utf-8') for p in sorted(Path(a.ink).glob('*.ink')))
names = set(re.findall(r'^\s*VAR\s+(\w+)\s*=', ink, re.M)); knots, at = set(), ''
for m in re.finditer(r'^\s*(={1,3})\s*(\w+)', ink, re.M):
    if len(m[1]) > 1: at = m[2]; knots.add(at)
    else: knots.add(f'{at}.{m[2]}')
plain = lambda s: re.sub(r'\s+', ' ', s.replace('\\"', '"').replace('[', '').replace(']', ''))
said = plain(ink); src = Path(a.source); wrong = []; files = sorted(src.glob('*.cpp'))
T = r'TEXT\("((?:[^"\\]|\\.)*)"\)'
for f in files:
    code = re.sub(r'(?<!:)//.*$', '', f.read_text(encoding='utf-8'), flags=re.M); own = f.with_suffix('.h'); head = own.read_text(encoding='utf-8') if own.exists() else ''
    def look(pattern, right, what):
        for m in re.finditer(pattern+T, code):
            if not right(m[1]): wrong.append(f'{f.name}:{code.count(chr(10), 0, m.start())+1} {what} "{m[1]}"')
    look(r'(?<![\w>.])(?:Piece|Set|LakeKit)\(', kit.__contains__, 'no such piece'); look(r'\bWear\(', kit.__contains__, 'no such piece')
    look(r'Story->Begin\(', knots.__contains__, 'no such knot'); look(r'\b(?:Holding|Said)\(', lambda s: plain(s) in said, 'not in the script')
    look(r'Story->(?:Is|Text|Number|Mark|Set)\(', names.__contains__, 'no such variable')
    s, e = re.search(r'StageName\[\]\s*=\s*\{(.*?)\};', code, re.S), re.search(r'enum class EStage[^{]*\{([^}]*)\}', head+code)
    if s and e and re.findall(T, s[1]) != re.findall(r'\w+', e[1]): wrong.append(f'{f.name} StageName and EStage differ')
print('\n'.join('WRONG '+w for w in wrong) or f'CHECK {len(files)} files are right'); sys.exit(bool(wrong))
