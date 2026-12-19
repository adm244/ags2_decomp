#!/usr/bin/env bash
# gcp_device_code.sh - Google OAuth DEVICE-CODE consent for the cloud-platform scope,
# using whatever client_id/client_secret exists in the pool (/workspace/.pool/credentials.json,
# entry MEGADAEMON_GOOGLE_ADC) or in the environment (GCP_OAUTH_CLIENT_ID / _SECRET).
#
# WHAT IT DOES
#   1. POST https://oauth2.googleapis.com/device/code  (client_id + scope cloud-platform)
#   2. prints the verification URL and the user code and polls the token endpoint until
#      the owner approves (or --timeout expires)
#   3. writes the token to --out (mode 600) if approved
#
# MEASURED 2026-12-19: the pooled client is REJECTED for the device flow:
#   device/code -> HTTP 401 {"error":"invalid_client","error_description":"Invalid client type."}
#   token exchange -> HTTP 401 {"error":"invalid_client","error_description":"This client is not allowed to use the device flow."}
# In that case this script prints the verdict and the manual alternative and exits 3.
#
#   gcp_device_code.sh --probe-only     # only the first request, exit immediately
#   gcp_device_code.sh --timeout 600    # full flow (prints the code, polls)
set -u -o pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
POOL_JSON="${WS_POOL_JSON:-/workspace/.pool/credentials.json}"
PROBE_ONLY=0
TIMEOUT=600
OUT=""
while [ $# -gt 0 ]; do
  case "$1" in
    --probe-only) PROBE_ONLY=1; shift ;;
    --timeout) TIMEOUT="$2"; shift 2 ;;
    --out) OUT="$2"; shift 2 ;;
    --pool) POOL_JSON="$2"; shift 2 ;;
    -h|--help) sed -n '2,20p' "$0"; exit 0 ;;
    *) echo "unknown argument: $1"; exit 64 ;;
  esac
done

PROBE_ONLY="$PROBE_ONLY" TIMEOUT="$TIMEOUT" OUT="$OUT" POOL_JSON="$POOL_JSON" python3 - <<'PY'
import json, os, sys, time, urllib.error, urllib.parse, urllib.request

SCOPE = 'https://www.googleapis.com/auth/cloud-platform'
pool_path = os.environ['POOL_JSON']
cid = os.environ.get('GCP_OAUTH_CLIENT_ID', '')
csec = os.environ.get('GCP_OAUTH_CLIENT_SECRET', '')
if (not cid or not csec) and os.path.exists(pool_path):
    try:
        adc = json.loads(json.load(open(pool_path)).get('MEGADAEMON_GOOGLE_ADC', '{}'))
        cid = cid or adc.get('client_id', '')
        csec = csec or adc.get('client_secret', '')
    except Exception as e:
        print('cannot read the pool (%s)' % e)
print('[device] client_id present: %s, client_secret present: %s' % (bool(cid), bool(csec)))
if not cid:
    print('[device] no client_id: set GCP_OAUTH_CLIENT_ID/_SECRET or materialise /workspace/.pool')
    sys.exit(2)


def post(url, form, timeout=25):
    data = urllib.parse.urlencode(form).encode()
    req = urllib.request.Request(url, data=data, headers={'Content-Type': 'application/x-www-form-urlencoded'})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, json.loads(r.read().decode())
    except urllib.error.HTTPError as e:
        raw = e.read().decode('utf-8', 'replace')
        try:
            return e.code, json.loads(raw)
        except Exception:
            return e.code, {'error': raw[:200]}
    except Exception as e:
        return -1, {'error': type(e).__name__, 'error_description': str(e)[:160]}


MANUAL = '''
MANUAL ALTERNATIVE (the one that works - no device flow involved):
  1. open  https://console.cloud.google.com/iam-admin/serviceaccounts
  2. pick/create the project, then Create service account
  3. grant: Compute Instance Admin (v1), Service Usage Admin, Vertex AI User
  4. Keys -> Add key -> Create new key -> JSON -> download
  5. save it as  /workspace/secrets_in/gcp_service_account.json  (chmod 600)
  6. run  bash /workspace/tools/lanes/provision.sh  -- the gcp lane takes it from there
'''

st, j = post('https://oauth2.googleapis.com/device/code', {'client_id': cid, 'scope': SCOPE})
if st != 200 or 'device_code' not in j:
    print('[device] POST oauth2.googleapis.com/device/code -> HTTP %s error=%s (%s)' % (
        st, j.get('error'), j.get('error_description', '')))
    # does the token endpoint accept this client for the device grant at all?
    st2, j2 = post('https://oauth2.googleapis.com/token', {
        'client_id': cid, 'client_secret': csec, 'device_code': 'probe-not-a-real-code',
        'grant_type': 'urn:ietf:params:oauth:grant-type:device_code'})
    print('[device] probe exchange   -> HTTP %s error=%s (%s)' % (st2, j2.get('error'), j2.get('error_description', '')))
    print('[device] VERDICT: the device-code flow is NOT allowed for this OAuth client.')
    print(MANUAL)
    sys.exit(3)

url = j.get('verification_url') or j.get('verification_uri')
code = j.get('user_code')
interval = max(5, int(j.get('interval', 5)))
print('[device] OPEN THIS URL:  %s' % url)
print('[device] AND TYPE THIS CODE:  %s' % code)
print('[device] the code expires in %s min; waiting for approval...' % (int(j.get('expires_in', 1800)) // 60))
if os.environ.get('PROBE_ONLY') == '1':
    print('[device] probe-only: stopping after the first request')
    sys.exit(0)
deadline = time.time() + int(os.environ.get('TIMEOUT', '600'))
while time.time() < deadline:
    time.sleep(interval)
    st, j = post('https://oauth2.googleapis.com/token', {
        'client_id': cid, 'client_secret': csec, 'device_code': j.get('device_code', j.get('device_code', '')),
        'grant_type': 'urn:ietf:params:oauth:grant-type:device_code'})
    err = j.get('error')
    if st == 200 and j.get('access_token'):
        out = os.environ.get('OUT', '')
        if out:
            fd = os.open(out, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
            with os.fdopen(fd, 'w') as fh:
                json.dump({'access_token': j['access_token'], 'scope': j.get('scope'),
                           'expires_at': time.time() + int(j.get('expires_in', 3600))}, fh)
            print('[device] APPROVED; token written to %s (mode 600)' % out)
        else:
            print('[device] APPROVED (token kept in memory; pass --out FILE to store it)')
        sys.exit(0)
    if err == 'authorization_pending' or err == 'slow_down':
        continue
    print('[device] token poll -> HTTP %s error=%s (%s)' % (st, err, j.get('error_description', '')))
    sys.exit(3)
print('[device] timed out without approval')
sys.exit(4)
PY
