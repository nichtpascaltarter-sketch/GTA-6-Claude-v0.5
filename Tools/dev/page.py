#!/usr/bin/env python3
"""page.py URL [grep-regex]  - fetch a web page and print its readable text (or only matching lines with context).
Epic documentation: https://dev.epicgames.com/documentation/en-us/unreal-engine/<slug>
Run with: python3 -I page.py URL [regex]"""
import sys, re, html, subprocess, hashlib, os
url = sys.argv[1]
cache = __import__('os').path.expanduser('~/.cache/borderline-pages')
os.makedirs(cache, exist_ok=True)
f = os.path.join(cache, hashlib.sha1(url.encode()).hexdigest() + '.html')
if not os.path.exists(f) or os.path.getsize(f) == 0:
    r = subprocess.run(['curl', '-sL', '-m', '90', '-A', 'Mozilla/5.0', '-o', f, '-w', '%{http_code} %{url_effective}', url], capture_output=True, text=True)
    print('HTTP', r.stdout, file=sys.stderr)
s = open(f, encoding='utf8', errors='replace').read()
m = re.search(r'(?is)<title[^>]*>(.*?)</title>', s)
print('TITLE:', html.unescape(m.group(1)).strip() if m else '-')
t = re.sub(r'(?is)<(script|style|svg|noscript)[^>]*>.*?</\1>', '', s)
t = re.sub(r'(?i)<(br|/p|/li|/tr|/h[1-6]|/div|/td|/th)[^>]*>', '\n', t)
t = re.sub(r'(?s)<[^>]+>', ' ', t)
t = html.unescape(t)
t = re.sub(r'[ \t\r\f\v]+', ' ', t)
lines = [l.strip() for l in t.split('\n')]
lines = [l for l in lines if l]
if len(sys.argv) > 2:
    rx = re.compile(sys.argv[2], re.I)
    keep = set()
    for i, l in enumerate(lines):
        if rx.search(l):
            keep.update(range(max(0, i - 2), min(len(lines), i + 3)))
    last = -5
    for i in sorted(keep):
        if i > last + 1:
            print('---')
        print(f'{i}: {lines[i][:600]}')
        last = i
else:
    print('\n'.join(lines))
