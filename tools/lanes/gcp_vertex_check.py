#!/usr/bin/env python3
"""gcp_vertex_check.py - does a KEYLESS Vertex Gemini lane work with this service-account key?

'Keyless' = no AI-Studio API key: the OAuth token minted from the SA key authorises the call.
It lists the publisher models of the project's region and calls generateContent on the first
'flash-lite' / 'flash' model. Prints HTTP status codes and the first characters of the answer.

  gcp_vertex_check.py --sa /workspace/secrets_in/gcp_service_account.json [--location us-central1]
                      [--from-metadata]    # run INSIDE the VM: token from the metadata server, no key
"""
import argparse, json, sys, urllib.request
import gcp_auth as GA
MODELS = ['gemini-3.5-flash-lite', 'gemini-2.5-flash', 'gemini-2.0-flash-001', 'gemini-1.5-flash']


def metadata_token():
    req = urllib.request.Request(
        'http://metadata.google.internal/computeMetadata/v1/instance/service-accounts/default/token',
        headers={'Metadata-Flavor': 'Google'})
    with urllib.request.urlopen(req, timeout=5) as r:
        return json.load(r)['access_token']


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--sa', default='')
    ap.add_argument('--location', default='us-central1')
    ap.add_argument('--from-metadata', action='store_true')
    ap.add_argument('--project', default='')
    a = ap.parse_args()
    if a.from_metadata:
        access = metadata_token()
        project = a.project
        print('[vertex] token from the metadata server')
    else:
        import os
        if not a.sa or not os.path.exists(a.sa):
            print('[vertex] no service-account key at %s -> cannot verify the keyless lane' % a.sa)
            return 2
        st, tok = GA.sa_token(a.sa)
        if st != 200 or 'access_token' not in tok:
            print('[vertex] token mint FAILED: HTTP', st, tok.get('error'))
            return 2
        access = tok['access_token']
        project = a.project or tok.get('_project_id', '')
    host = 'https://%s-aiplatform.googleapis.com' % a.location
    print('[vertex] project=%s location=%s' % (project, a.location))
    s, j = GA.call('GET', '%s/v1/projects/%s/locations/%s/publishers/google/models?pageSize=100' % (host, project, a.location), access)
    print('[vertex] list publisher models -> HTTP %s' % s)
    ids = [m.get('name', '').split('/')[-1] for m in j.get('publisherModels', j.get('models', []))] if s == 200 else []
    if ids:
        print('[vertex] models:', ', '.join(ids[:12]))
    models = [m for m in MODELS if m in ids] + [i for i in ids if 'flash' in i] + MODELS
    seen = set()
    for m in models:
        if m in seen:
            continue
        seen.add(m)
        url = '%s/v1/projects/%s/locations/%s/publishers/google/models/%s:generateContent' % (host, project, a.location, m)
        s, j = GA.call('POST', url, access, {'contents': [{'role': 'user', 'parts': [{'text': 'Reply with exactly: OK'}]}]})
        txt = ''
        try:
            txt = j['candidates'][0]['content']['parts'][0]['text'][:60]
        except Exception:
            pass
        err = ''
        if isinstance(j.get('error'), dict):
            err = str(j['error'].get('status', '')) + ' ' + str(j['error'].get('message', ''))[:140]
        print('[vertex] %s generateContent -> HTTP %s %s %s' % (m, s, txt, err))
        if s == 200:
            print('[vertex] KEYLESS VERTEX LANE WORKS')
            return 0
        if s in (400, 401, 403):
            break
    print('[vertex] KEYLESS VERTEX LANE DOES NOT WORK (see statuses above)')
    return 1


if __name__ == '__main__':
    sys.exit(main())
