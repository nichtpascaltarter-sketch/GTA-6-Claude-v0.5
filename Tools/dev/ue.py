#!/usr/bin/env python3
"""ue.py PATH [regex] - print Epic's 5.9 API page as text. PATH like Runtime/Engine/AActor or Runtime/Engine/AActor/SetActorLocation
Run with python3 -I. Uses the documentation server's JSON."""
import sys, os, re, json, html, subprocess, hashlib
path = sys.argv[1].strip('/')
rx = re.compile(sys.argv[2], re.I) if len(sys.argv) > 2 else None
slug = 'en-us/unreal-engine/' + (path if path.startswith('API/') or '/' not in path else 'API/' + path)
cache = __import__('os').path.expanduser('~/.cache/borderline-ue')
os.makedirs(cache, exist_ok=True)
f = os.path.join(cache, hashlib.sha1(slug.encode()).hexdigest() + '.json')
if not os.path.exists(f) or os.path.getsize(f) < 50:
    url = f'https://dev.epicgames.com/community/api/documentation/document.json?path={slug}&application_version=5.9'
    subprocess.run(['curl', '-s', '-m', '60', '-A', 'Mozilla/5.0', '-o', f, url], check=False)
raw = open(f, encoding='utf8', errors='replace').read()
try:
    d = json.loads(raw)
except Exception as e:
    print('no JSON:', raw[:300]); sys.exit(1)
def walk(o):
    if isinstance(o, dict):
        for k, v in o.items():
            if isinstance(v, str) and ('<' in v or k in ('title', 'description', 'content_html')):
                yield v
            else:
                yield from walk(v)
    elif isinstance(o, list):
        for v in o: yield from walk(v)
t = '\n'.join(walk(d))
t = re.sub(r'(?is)<(script|style|svg|noscript)[^>]*>.*?</\1>', '', t)
t = re.sub(r'(?i)<(br|/p|/li|/tr|/h[1-6]|/div|/td|/th)[^>]*>', '\n', t)
t = re.sub(r'(?s)<[^>]+>', ' ', t)
t = html.unescape(t)
t = re.sub(r'[ \t\r\f\v]+', ' ', t)
lines = [l.strip() for l in t.split('\n') if l.strip()]
if rx:
    keep = set()
    for i, l in enumerate(lines):
        if rx.search(l): keep.update(range(max(0, i - 1), min(len(lines), i + 12)))
    last = -5
    for i in sorted(keep):
        if i > last + 1: print('---')
        print(lines[i][:400]); last = i
else:
    print('\n'.join(lines))
