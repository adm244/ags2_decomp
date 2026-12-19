import json
import os
import subprocess
import urllib.request

TOKEN = os.environ['GITHUB_TOKEN']


def api(url):
    req = urllib.request.Request(url, headers={
        'Authorization': 'Bearer ' + TOKEN,
        'Accept': 'application/vnd.github+json',
    })
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return json.loads(r.read().decode())
    except Exception as e:
        return {'_err': str(e)}


repos = []
page = 1
while page <= 3:
    d = api('https://api.github.com/user/repos?per_page=100&affiliation=owner&page=%d' % page)
    if not isinstance(d, list) or not d:
        break
    repos += [r['full_name'] for r in d]
    page += 1

print('repos scanned:', len(repos))
hits = 0
for full in repos:
    d = api('https://api.github.com/repos/%s/actions/secrets' % full)
    if isinstance(d, dict) and d.get('total_count'):
        hits += 1
        print('\n### %s  (%d)' % (full, d['total_count']))
        for s in d.get('secrets', []):
            print('   ', s['name'])
print('\nrepos with secrets:', hits)
