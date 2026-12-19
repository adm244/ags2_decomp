#!/usr/bin/env python3
"""oci_provision.py - boot an Oracle Cloud Always Free worker from an OCI API-key config.

  oci_provision.py --config /workspace/secrets_in/oci_config --key /workspace/secrets_in/oci_key.pem \
      --startup tools/lanes/worker_startup.sh [--env-file /workspace/.pool/worker.env] \
      [--shape VM.Standard.E2.1.Micro] [--display ags2-worker] [--dry-run]

REST only (no oci CLI). Signs every request with the RSA key of the API key pair
(OCI's 'Signature version="1"' scheme). The key is read in-process; nothing secret
is printed or put in argv.

Flow: availability domains -> existing public subnet (else create VCN + gateway + route +
security list + subnet) -> pick a platform image -> LaunchInstance (Always Free shapes:
VM.Standard.E2.1.Micro first, then VM.Standard.A1.Flex 1 OCPU/6 GB) -> wait RUNNING ->
public IP + ssh command.
"""
import argparse, base64, datetime, email.utils, hashlib, json, os, sys, time, urllib.error, urllib.request
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding


class OCI:
    def __init__(self, config_path, key_path):
        sec = {}
        cur = None
        for line in open(config_path):
            line = line.strip()
            if line.startswith('[') and line.endswith(']'):
                cur = line[1:-1]
                sec.setdefault(cur, {})
            elif '=' in line and cur:
                k, v = line.split('=', 1)
                sec[cur][k.strip()] = v.strip()
        c = sec.get('DEFAULT', sec.get('DEFAULT', {}))
        self.user = c['user']
        self.tenancy = c['tenancy']
        self.fingerprint = c['fingerprint']
        self.region = c['region']
        kf = c.get('key_file', '')
        self.key = serialization.load_pem_private_key(open(key_path, 'rb').read(), password=None)
        self.base = 'https://iaas.%s.oraclecloud.com' % self.region

    def req(self, method, path, query=None, body=None):
        url = self.base + path + (('?' + query) if query else '')
        target = (path + (('?' + query) if query else '')).lower()
        date = email.utils.formatdate(usegmt=True)
        hdrs = {'date': date, 'host': 'iaas.%s.oraclecloud.com' % self.region}
        payload = b''
        if body is not None:
            payload = json.dumps(body).encode()
            hdrs['content-type'] = 'application/json'
            hdrs['content-length'] = str(len(payload))
            hdrs['x-content-sha256'] = base64.b64encode(hashlib.sha256(payload).digest()).decode()
        names = ['date', '(request-target)', 'host'] + [k for k in ('content-length', 'content-type', 'x-content-sha256') if k in hdrs]
        lines = []
        for n in names:
            lines.append('%s: %s' % (n, target if n == '(request-target)' else hdrs[n]))
        signing = '\n'.join(lines)
        sig = base64.b64encode(self.key.sign(signing.encode(), padding.PKCS1v15(), hashes.SHA256())).decode()
        auth = ('Signature version="1",keyId="%s/%s/%s",algorithm="rsa-sha256",headers="%s",signature="%s"'
                % (self.tenancy, self.user, self.fingerprint, ' '.join(names), sig))
        h = {'Authorization': auth, 'Date': date, 'Accept': 'application/json', 'Host': hdrs['host']}
        if body is not None:
            h['Content-Type'] = hdrs['content-type']
            h['Content-Length'] = hdrs['content-length']
            h['x-content-sha256'] = hdrs['x-content-sha256']
        r = urllib.request.Request(url, data=payload if body is not None else None, headers=h, method=method)
        try:
            with urllib.request.urlopen(r, timeout=60) as resp:
                raw = resp.read().decode('utf-8', 'replace')
                return resp.status, (json.loads(raw) if raw.strip() else {})
        except urllib.error.HTTPError as ex:
            raw = ex.read().decode('utf-8', 'replace')
            try:
                return ex.code, json.loads(raw)
            except Exception:
                return ex.code, {'_raw': raw[:300]}
        except Exception as ex:
            return -1, {'error': type(ex).__name__, 'message': str(ex)[:160]}


def log(*a):
    print('[oci]', *a, flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--config', required=True)
    ap.add_argument('--key', required=True)
    ap.add_argument('--startup', required=True)
    ap.add_argument('--env-file', default='')
    ap.add_argument('--shape', default='VM.Standard.E2.1.Micro')
    ap.add_argument('--display', default='ags2-worker')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--out', default='')
    a = ap.parse_args()
    for p in (a.config, a.key, a.startup):
        if not os.path.exists(p):
            log('missing', p)
            return 2
    try:
        c = OCI(a.config, a.key)
    except Exception as ex:
        log('cannot read the config/key:', str(ex)[:160])
        return 2
    log('region=%s tenancy=%s' % (c.region, c.tenancy[-12:]))
    if a.dry_run:
        log('DRY RUN: would launch %s named %s' % (a.shape, a.display))
        return 0

    st, ads = c.req('GET', '/20160918/availabilityDomains', 'compartmentId=' + c.tenancy)
    if st != 200 or not isinstance(ads, list) or not ads:
        log('availabilityDomains -> HTTP %s %s' % (st, str(ads)[:160]))
        return 3
    ad = ads[0]['name']

    # --- a public subnet (existing, else create the minimum network) ------------
    st, subs = c.req('GET', '/20160918/subnets', 'compartmentId=' + c.tenancy)
    subnet_id = ''
    if st == 200 and isinstance(subs, list):
        for s in subs:
            if s.get('prohibitPublicIpOnVnic') is False and s.get('lifecycleState') == 'AVAILABLE':
                subnet_id = s['id']
                break
    if not subnet_id:
        log('no usable public subnet; creating VCN + internet gateway + route + subnet')
        st, vcn = c.req('POST', '/20160918/vcns', None, {
            'compartmentId': c.tenancy, 'cidrBlock': '10.0.0.0/16', 'displayName': 'ags2-vcn',
            'dnsLabel': 'ags2vcn'})
        if st != 200:
            log('create VCN -> HTTP %s %s' % (st, str(vcn)[:200]))
            return 4
        vcn_id = vcn['id']
        st, igw = c.req('POST', '/20160918/internetGateways', None, {
            'compartmentId': c.tenancy, 'vcnId': vcn_id, 'displayName': 'ags2-igw', 'isEnabled': True})
        if st != 200:
            log('create IGW -> HTTP %s %s' % (st, str(igw)[:200]))
            return 4
        rtb = vcn.get('defaultRouteTableId', '')
        if rtb:
            st, _ = c.req('PUT', '/20160918/routeTables/' + rtb, None, {
                'routeRules': [{'destination': '0.0.0.0/0', 'destinationType': 'CIDR_BLOCK', 'networkEntityId': igw['id']}]})
            log('default route table -> HTTP %s' % st)
        sl = vcn.get('defaultSecurityListId', '')
        if sl:
            c.req('PUT', '/20160918/securityLists/' + sl, None, {
                'ingressSecurityRules': [{'protocol': '6', 'source': '0.0.0.0/0', 'sourceType': 'CIDR_BLOCK',
                                          'tcpOptions': {'destinationPortRange': {'min': 22, 'max': 22}}}],
                'egressSecurityRules': [{'protocol': 'all', 'destination': '0.0.0.0/0', 'destinationType': 'CIDR_BLOCK'}]})
        st, subnet = c.req('POST', '/20160918/subnets', None, {
            'compartmentId': c.tenancy, 'vcnId': vcn_id, 'cidrBlock': '10.0.1.0/24', 'displayName': 'ags2-subnet',
            'dnsLabel': 'ags2sub', 'routeTableId': rtb} if rtb else {
            'compartmentId': c.tenancy, 'vcnId': vcn_id, 'cidrBlock': '10.0.1.0/24', 'displayName': 'ags2-subnet', 'dnsLabel': 'ags2sub'})
        if st != 200:
            log('create subnet -> HTTP %s %s' % (st, str(subnet)[:200]))
            return 4
        subnet_id = subnet['id']
        log('subnet created', subnet_id[-12:])

    # --- a platform image --------------------------------------------------------
    st, imgs = c.req('GET', '/20160918/images', 'compartmentId=%s&operatingSystem=Canonical%%20Ubuntu&sortBy=TIMECREATED&sortOrder=DESC' % c.tenancy)
    image_id = ''
    if st == 200 and isinstance(imgs, list) and imgs:
        image_id = imgs[0]['id']
        log('image:', imgs[0].get('displayName'))
    else:
        log('images -> HTTP %s %s' % (st, str(imgs)[:160]))
        return 5

    # --- ssh key + cloud-init ----------------------------------------------------
    pub = ''
    for cand in ('/workspace/secrets_in/oci_ssh_key.pub', os.path.expanduser('~/.ssh/id_rsa.pub'), os.path.expanduser('~/.ssh/id_ed25519.pub')):
        if os.path.exists(cand):
            pub = open(cand).read().strip()
            break
    if not pub:
        log('no ssh public key found (put oci_ssh_key.pub in secrets_in); continuing without it')
    startup = open(a.startup).read()
    ud = '#!/bin/bash\nset -e\ncat > /run/ags2_worker.env <<\'EOF_ENV\'\n'
    if a.env_file and os.path.exists(a.env_file):
        ud += open(a.env_file).read().rstrip() + '\n'
    ud += 'EOF_ENV\nchmod 600 /run/ags2_worker.env\nexport WORKER_LANE=oci\n'
    ud += 'mkdir -p /workspace && cat > /root/ags2_start.sh <<\'EOF_START\'\n' + startup + '\nEOF_START\nbash /root/ags2_start.sh\n'

    shapes = [a.shape]
    if a.shape == 'VM.Standard.E2.1.Micro':
        shapes.append('VM.Standard.A1.Flex')
    inst = None
    for shape in shapes:
        det = {'compartmentId': c.tenancy, 'availabilityDomain': ad, 'displayName': a.display,
               'sourceDetails': {'sourceType': 'image', 'imageId': image_id},
               'createVnicDetails': {'subnetId': subnet_id, 'assignPublicIp': True},
               'metadata': {'user_data': base64.b64encode(ud.encode()).decode(),
                            'ssh_authorized_keys': pub} if pub else {'user_data': base64.b64encode(ud.encode()).decode()}}
        if shape == 'VM.Standard.A1.Flex':
            det['shape'] = shape
            det['shapeConfig'] = {'ocpus': 1, 'memoryInGBs': 6}
        else:
            det['shape'] = shape
        st, r = c.req('POST', '/20160918/instances', None, {'launchInstanceDetails': det})
        log('launch %s -> HTTP %s' % (shape, st))
        if st == 200:
            inst = r
            break
        log('  ', str(r.get('message', r))[:200])
    if not inst:
        return 6
    iid = inst['id']
    ip = ''
    for _ in range(40):
        st, r = c.req('GET', '/20160918/instances/' + iid)
        state = r.get('lifecycleState') if st == 200 else '?'
        if state == 'RUNNING':
            st, vn = c.req('GET', '/20160918/vnicAttachments', 'compartmentId=%s&instanceId=%s' % (c.tenancy, iid))
            if st == 200 and vn:
                for att in vn:
                    if att.get('lifecycleState') == 'ATTACHED':
                        st, v = c.req('GET', '/20160918/vnics/' + att['vnicId'])
                        ip = v.get('publicIp', '') or ip
            break
        log('state', state)
        time.sleep(15)
    log('INSTANCE=%s IP=%s shape=%s' % (a.display, ip or 'pending', a.shape))
    if ip:
        log('ssh ubuntu@%s  (log: sudo tail -f /var/log/ags2_worker.log)' % ip)
    if a.out:
        json.dump({'instance': a.display, 'id': iid, 'ip': ip, 'shape': a.shape}, open(a.out, 'w'), indent=1)
    return 0 if ip else 7


if __name__ == '__main__':
    sys.exit(main())
