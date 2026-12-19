import json
import os
import time
import urllib.request

KEY = os.environ['GEMINI_API_KEY']
BASE = 'https://generativelanguage.googleapis.com/v1beta'


def get(url):
    t0 = time.time()
    try:
        with urllib.request.urlopen(url, timeout=30) as r:
            return r.status, r.read().decode('utf-8', 'replace'), time.time() - t0
    except Exception as e:
        body = ''
        if hasattr(e, 'read'):
            try:
                body = e.read().decode('utf-8', 'replace')
            except Exception:
                pass
        return getattr(e, 'code', -1), body or str(e), time.time() - t0


def post(url, payload):
    data = json.dumps(payload).encode()
    req = urllib.request.Request(url, data=data,
                                 headers={'Content-Type': 'application/json'})
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=90) as r:
            return r.status, r.read().decode('utf-8', 'replace'), time.time() - t0
    except Exception as e:
        body = ''
        if hasattr(e, 'read'):
            try:
                body = e.read().decode('utf-8', 'replace')
            except Exception:
                pass
        return getattr(e, 'code', -1), body or str(e), time.time() - t0


code, body, dt = get(BASE + '/models?key=' + KEY)
print('LIST MODELS http=%s t=%.2fs' % (code, dt))
if code == 200:
    data = json.loads(body)
    names = [m['name'] for m in data.get('models', [])]
    flash = [n for n in names if 'flash' in n.lower()]
    print('total models:', len(names))
    print('flash models:', flash[:20])
else:
    print(body[:600])
