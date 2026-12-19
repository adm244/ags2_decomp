#!/usr/bin/env python3
"""gcp_auth.py - mint an access token from a GCP service-account JSON key (stdlib + cryptography).

The key file is read from disk; the private key never leaves this process and is never
printed, logged or passed as an argument.
"""
import json, os, time, urllib.error, urllib.parse, urllib.request


def _b64u(b):
    import base64
    return base64.urlsafe_b64encode(b).rstrip(b'=').decode()


def sa_token(sa_path, scope='https://www.googleapis.com/auth/cloud-platform'):
    """Return (status, dict). dict is the token response or {'error': ...}."""
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import padding
    sa = json.load(open(sa_path))
    if sa.get('type') != 'service_account':
        return 0, {'error': 'not_a_service_account_json', 'type': sa.get('type')}
    now = int(time.time())
    header = {'alg': 'RS256', 'typ': 'JWT'}
    claim = {'iss': sa['client_email'], 'scope': scope, 'aud': sa.get('token_uri', 'https://oauth2.googleapis.com/token'),
             'iat': now, 'exp': now + 3600}
    signing_input = (_b64u(json.dumps(header).encode()) + '.' + _b64u(json.dumps(claim).encode())).encode()
    key = serialization.load_pem_private_key(sa['private_key'].encode(), password=None)
    sig = key.sign(signing_input, padding.PKCS1v15(), hashes.SHA256())
    assertion = signing_input.decode() + '.' + _b64u(sig)
    data = urllib.parse.urlencode({'grant_type': 'urn:ietf:params:oauth:grant-type:jwt-bearer',
                                   'assertion': assertion}).encode()
    req = urllib.request.Request(sa.get('token_uri', 'https://oauth2.googleapis.com/token'), data=data,
                                 headers={'Content-Type': 'application/x-www-form-urlencoded'})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            j = json.load(r)
            j['_project_id'] = sa.get('project_id', '')
            j['_client_email'] = sa.get('client_email', '')
            return r.status, j
    except urllib.error.HTTPError as e:
        try:
            j = json.loads(e.read().decode())
        except Exception:
            j = {'error': 'http_%d' % e.code}
        return e.code, j
    except Exception as e:
        return -1, {'error': type(e).__name__, 'message': str(e)[:160]}


def call(method, url, token, body=None, timeout=60):
    hdr = {'Authorization': 'Bearer ' + token, 'User-Agent': 'ags2-lanes', 'Accept': 'application/json'}
    data = None
    if body is not None:
        data = json.dumps(body).encode()
        hdr['Content-Type'] = 'application/json'
    req = urllib.request.Request(url, data=data, headers=hdr, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            raw = r.read().decode('utf-8', 'replace')
            try:
                return r.status, json.loads(raw) if raw else {}
            except Exception:
                return r.status, {'_raw': raw[:300]}
    except urllib.error.HTTPError as e:
        raw = e.read().decode('utf-8', 'replace')
        try:
            return e.code, json.loads(raw)
        except Exception:
            return e.code, {'_raw': raw[:300]}
    except Exception as e:
        return -1, {'error': type(e).__name__, 'message': str(e)[:160]}
