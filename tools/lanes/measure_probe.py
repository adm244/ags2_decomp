#!/usr/bin/env python3
"""measure_probe.py - live measurements for the unlock lanes (no secret is ever printed).

Writes /workspace/tools/lanes/measurements.json with HTTP status codes and error ids only.
Never prints or logs a credential value: tokens stay in memory.
"""
import json, os, socket, ssl, sys, time, urllib.parse, urllib.request, urllib.error

OUT = {}
def rec(name, **kw):
    OUT[name] = kw
    print(name, json.dumps(kw)[:300])

def http(method, url, data=None, headers=None, timeout=25):
    req = urllib.request.Request(url, data=data, headers=headers or {}, method=method)
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            body = r.read().decode('utf-8', 'replace')
            return r.status, body, time.time() - t0
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode('utf-8', 'replace'), time.time() - t0
    except Exception as e:
        return -1, '%s: %s' % (type(e).__name__, str(e)[:160]), time.time() - t0

def jbody(t):
    try:
        return json.loads(t)
    except Exception:
        return {}

# ---------- control probes (the sandbox accepts some TCP; prove the probes are real) ----------
def tcp(host, port, timeout=6):
    try:
        s = socket.create_connection((host, port), timeout=timeout)
        s.close()
        return 'open'
    except Exception as e:
        return type(e).__name__ + ':' + str(e)[:60]

try:
    rec('control_closed_port_https_9443', result=tcp('oauth2.googleapis.com', 9443))
    st, b, dt = http('GET', 'https://oauth2.googleapis.com:9443/')
    rec('control_closed_port_http', status=st, body=b[:80])
except Exception as e:
    rec('control_closed_port', err=str(e)[:120])
try:
    st, b, dt = http('GET', 'https://no-such-host-zzz-4711.example.invalid/')
    rec('control_bogus_host', status=st, body=b[:80])
except Exception as e:
    rec('control_bogus_host', err=str(e)[:120])

# ---------- the Google authorized_user credential of the pool ----------
pool = json.load(open('/workspace/.pool/credentials.json'))
adc = json.loads(pool['MEGADAEMON_GOOGLE_ADC'])
cid = adc.get('client_id', '')
csec = adc.get('client_secret', '')
rt = adc.get('refresh_token', '')

# token refresh
data = urllib.parse.urlencode({'client_id': cid, 'client_secret': csec,
                               'refresh_token': rt, 'grant_type': 'refresh_token'}).encode()
st, b, dt = http('POST', 'https://oauth2.googleapis.com/token', data,
                 {'Content-Type': 'application/x-www-form-urlencoded'})
tok_resp = jbody(b)
rec('adc_refresh_token', status=st, error=tok_resp.get('error'),
    error_description=(tok_resp.get('error_description') or '')[:120],
    scope=tok_resp.get('scope'), expires_in=tok_resp.get('expires_in'))
access = tok_resp.get('access_token', '')
if access:
    H = {'Authorization': 'Bearer ' + access, 'User-Agent': 'ags2-lanes-probe'}
    probes = [
        ('google_cloudresourcemanager_v1_projects', 'GET', 'https://cloudresourcemanager.googleapis.com/v1/projects'),
        ('google_compute_v1_projects', 'GET', 'https://compute.googleapis.com/compute/v1/projects'),
        ('google_serviceusage_v1_services', 'GET', 'https://serviceusage.googleapis.com/v1/services?filter=state:ENABLED'),
        ('google_generativelanguage_models', 'GET', 'https://generativelanguage.googleapis.com/v1beta/models'),
        ('google_apikeys_v2_keys', 'GET', 'https://apikeys.googleapis.com/v2/projects/-/locations/global/keys'),
        ('google_run_v2_services', 'GET', 'https://run.googleapis.com/v2/projects/-/locations/-/services'),
        ('google_drive_v3_files', 'GET', 'https://www.googleapis.com/drive/v3/files?pageSize=1'),
        ('google_oauth2_userinfo', 'GET', 'https://openidconnect.googleapis.com/v1/userinfo'),
    ]
    for name, m, url in probes:
        st, b, dt = http(m, url, headers=H)
        j = jbody(b)
        err = j.get('error')
        if isinstance(err, dict):
            err = {k: err.get(k) for k in ('code', 'message', 'status')}
            if isinstance(err.get('message'), str):
                err['message'] = err['message'][:180]
        rec(name, status=st, error=err)

# ---------- device-code flow with the SAME client ----------
DC_SCOPE = 'https://www.googleapis.com/auth/cloud-platform'
data = urllib.parse.urlencode({'client_id': cid, 'scope': DC_SCOPE}).encode()
st, b, dt = http('POST', 'https://oauth2.googleapis.com/device/code', data,
                 {'Content-Type': 'application/x-www-form-urlencoded'},
                 timeout=20)
j = jbody(b)
rec('device_code_request', status=st, error=j.get('error'),
    error_description=(j.get('error_description') or '')[:200],
    has_user_code=bool(j.get('user_code')), has_device_code=bool(j.get('device_code')),
    verification_url=j.get('verification_url') or j.get('verification_uri'),
    interval=j.get('interval'), expires_in=j.get('expires_in'))

# exchange of a bogus device code: tells whether the client is accepted for the device grant at all
data = urllib.parse.urlencode({'client_id': cid, 'client_secret': csec,
                               'device_code': 'bogus-probe-code',
                               'grant_type': 'urn:ietf:params:oauth:grant-type:device_code'}).encode()
st, b, dt = http('POST', 'https://oauth2.googleapis.com/token', data,
                 {'Content-Type': 'application/x-www-form-urlencoded'}, timeout=20)
j = jbody(b)
rec('device_code_bogus_exchange', status=st, error=j.get('error'),
    error_description=(j.get('error_description') or '')[:200])

# ---------- GitHub (the fallback lane) ----------
sess = {}
for line in open('/workspace/.pool/session.env'):
    if '=' in line and not line.startswith('#'):
        k, v = line.strip().split('=', 1)
        sess[k] = v
gh = sess.get('GITHUB_TOKEN', os.environ.get('GITHUB_TOKEN', ''))
if gh:
    GH = {'Authorization': 'Bearer ' + gh, 'User-Agent': 'ags2-lanes-probe',
          'Accept': 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28'}
    st, b, dt = http('GET', 'https://api.github.com/user', headers=GH)
    j = jbody(b)
    rec('github_user', status=st, login=j.get('login'), scopes=None)
    st, b, dt = http('GET', 'https://api.github.com/user', headers=dict(GH, Authorization=None) if False else GH)
    hdr_scopes = None
    for repo in ('boolforge/ags2_decomp', 'boolforge/megadaemon', 'adm244/ags2_decomp'):
        st, b, dt = http('GET', 'https://api.github.com/repos/' + repo, headers=GH)
        j = jbody(b)
        rec('github_repo_' + repo.replace('/', '_'), status=st,
            permissions=j.get('permissions'), default_branch=j.get('default_branch'),
            private=j.get('private'), push=None)
    for repo, path in (
        ('boolforge/ags2_decomp', '/actions/permissions'),
        ('boolforge/ags2_decomp', '/actions/workflows'),
        ('boolforge/megadaemon', '/actions/workflows'),
        ('boolforge/ags2_decomp', '/branches/pre250'),
        ('boolforge/ags2_decomp', '/contents/.github/workflows'),
    ):
        st, b, dt = http('GET', 'https://api.github.com/repos/%s%s' % (repo, path), headers=GH)
        j = jbody(b)
        if isinstance(j, dict) and 'workflows' in j:
            summary = [w.get('name') or w.get('path') for w in j['workflows']]
        elif isinstance(j, dict) and 'enabled' in j and 'allowed_actions' in j:
            summary = j
        elif isinstance(j, dict) and j.get('message'):
            summary = j.get('message')
        else:
            summary = str(j)[:160]
        rec('github_%s%s' % (repo.replace('/', '_'), path.replace('/', '_')), status=st, summary=summary)

# ---------- the console URLs the owner will open ----------
for name, url in [
    ('url_gcp_serviceaccounts', 'https://console.cloud.google.com/iam-admin/serviceaccounts'),
    ('url_gcp_credentials', 'https://console.cloud.google.com/apis/credentials'),
    ('url_gcp_device_verify', 'https://www.google.com/device'),
    ('url_oracle_tokens', 'https://cloud.oracle.com/identity/domains/my-profile/auth-tokens'),
    ('url_oracle_apikeys', 'https://cloud.oracle.com/identity/domains/my-profile/api-keys'),
    ('url_fly_tokens', 'https://fly.io/user/personal_access_tokens'),
    ('url_github_actions', 'https://github.com/boolforge/ags2_decomp/actions'),
]:
    st, b, dt = http('GET', url, headers={'User-Agent': 'Mozilla/5.0 probe'}, timeout=20)
    rec(name, status=st, final_len=len(b))

json.dump(OUT, open('/workspace/tools/lanes/measurements.json', 'w'), indent=1, sort_keys=True)
print('WROTE /workspace/tools/lanes/measurements.json')
