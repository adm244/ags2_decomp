#!/usr/bin/env python3
"""gcp_provision.py - boot a free-tier GCP worker from a service-account JSON key.

  gcp_provision.py --sa /workspace/secrets_in/gcp_service_account.json \
      --startup tools/lanes/worker_startup.sh [--env-file /workspace/.pool/worker.env] \
      [--zone us-central1-a] [--machine e2-micro] [--name ags2-worker] [--dry-run]

Steps (all REST, no gcloud CLI needed):
  1. mint an access token from the SA key (RS256 JWT bearer);
  2. enable compute.googleapis.com, aiplatform.googleapis.com (optional, --no-vertex skips);
  3. create the VM in a free-tier-eligible zone (us-central1 / us-west1 / us-east1) with the
     startup script and (optionally) a 'worker-env' metadata attribute holding the lane keys;
  4. wait for the instance to be RUNNING and print its public IP + the gcloud compute ssh command.

The SA key file is read in-process; no secret appears in argv or in the output.
"""
import argparse, json, os, sys, time
import gcp_auth as GA

FREE_ZONES = ['us-central1-a', 'us-west1-b', 'us-east1-b']
DEFAULT_PROJECT = ''


def log(*a):
    print('[gcp]', *a, flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--sa', required=True)
    ap.add_argument('--startup', required=True)
    ap.add_argument('--env-file', default='')
    ap.add_argument('--zone', default='')
    ap.add_argument('--machine', default='e2-micro')
    ap.add_argument('--instance', default='ags2-worker')
    ap.add_argument('--project', default='')
    ap.add_argument('--no-vertex', action='store_true')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--out', default='')
    a = ap.parse_args()

    if not os.path.exists(a.sa):
        log('no service-account key at', a.sa)
        return 2
    st, tok = GA.sa_token(a.sa)
    if st != 200 or 'access_token' not in tok:
        log('token mint FAILED: HTTP', st, tok.get('error'), str(tok.get('error_description', ''))[:160])
        return 3
    access = tok['access_token']
    project = a.project or tok.get('_project_id') or ''
    log('token OK (HTTP %d), sa=%s project=%s' % (st, tok.get('_client_email'), project))
    if not project:
        log('the SA key has no project_id and --project was not given')
        return 4

    if a.dry_run:
        log('DRY RUN: would enable APIs and create %s/%s in %s' % (a.machine, a.instance, a.zone or FREE_ZONES[0]))
        return 0

    # ---- 2. enable the APIs -------------------------------------------------
    for svc in ('compute.googleapis.com', 'serviceusage.googleapis.com'):
        s, j = GA.call('POST', 'https://serviceusage.googleapis.com/v1/projects/%s/services/%s:enable' % (project, svc), access, {})
        log('enable %s -> HTTP %s %s' % (svc, s, (j.get('error', {}) or {}).get('message', '')[:120] if isinstance(j.get('error'), dict) else ''))
    if not a.no_vertex:
        s, j = GA.call('POST', 'https://serviceusage.googleapis.com/v1/projects/%s/services/aiplatform.googleapis.com:enable' % project, access, {})
        log('enable aiplatform.googleapis.com -> HTTP %s' % s)
    time.sleep(3)

    # ---- 3. create the instance ---------------------------------------------
    startup_text = open(a.startup).read()
    md = {'startup-script': startup_text, 'worker-lane': 'gcp'}
    if a.env_file and os.path.exists(a.env_file):
        md['worker-env'] = open(a.env_file).read()   # read by worker_startup.sh, chmod 600 on the VM
        log('worker-env metadata attached from', a.env_file, '(values not printed)')
    else:
        log('no --env-file: the worker will run without lane keys (sweep works, drafting skips)')

    zones = [a.zone] if a.zone else FREE_ZONES
    last = None
    for zone in zones:
        body = {
            'name': a.instance,
            'machineType': 'zones/%s/machineTypes/%s' % (zone, a.machine),
            'disks': [{'boot': True, 'autoDelete': True,
                       'initializeParams': {'sourceImage': 'projects/debian-cloud/global/images/family/debian-12',
                                            'diskSizeGb': '30', 'diskType': 'zones/%s/diskTypes/pd-standard' % zone}}],
            'networkInterfaces': [{'network': 'global/networks/default',
                                   'accessConfigs': [{'type': 'ONE_TO_ONE_NAT', 'name': 'External NAT'}]}],
            'metadata': {'items': [{'key': k, 'value': v} for k, v in md.items()]},
            'tags': {'items': ['ags2-worker']},
            'labels': {'project': 'ags2-worker', 'lane': 'gcp'},
            'serviceAccounts': [],
        }
        url = 'https://compute.googleapis.com/compute/v1/projects/%s/zones/%s/instances' % (project, zone)
        s, j = GA.call('POST', url, access, body)
        if s == 200 and 'name' in j:
            log('instance create accepted in %s: operation %s' % (zone, j.get('name')))
            last = (zone, j.get('name'))
            break
        msg = (j.get('error', {}) or {}).get('message', json.dumps(j)[:200])
        log('create in %s -> HTTP %s %s' % (zone, s, str(msg)[:200]))
        if s == 403 and 'quota' in str(msg).lower():
            continue
        if s == 400 and 'alreadyExists' in str(msg):
            last = (zone, 'exists')
            break
    if not last:
        log('FAILED to create the instance in any free-tier zone')
        return 5
    zone, op = last

    # ---- 4. wait for RUNNING -------------------------------------------------
    ip = ''
    for _ in range(60):
        s, j = GA.call('GET', 'https://compute.googleapis.com/compute/v1/projects/%s/zones/%s/instances/%s' % (project, zone, a.instance), access)
        if s == 200:
            if j.get('status') == 'RUNNING':
                for nic in j.get('networkInterfaces', []):
                    for ac in nic.get('accessConfigs', []):
                        ip = ac.get('natIP', '') or ip
                log('instance RUNNING zone=%s ip=%s' % (zone, ip))
                break
            log('status', j.get('status'))
        else:
            log('describe -> HTTP', s)
        time.sleep(10)
    if not ip:
        log('instance did not report RUNNING+IP in 10 min; check the console')
        return 6
    log('SSH check (run from a machine with the Cloud SDK):')
    log('  gcloud compute ssh %s --zone %s --command "sudo tail -n 40 /var/log/ags2_worker.log"' % (a.instance, zone))
    log('  ssh (if you added your key) debian@' + ip)
    res = {'zone': zone, 'instance': a.instance, 'ip': ip, 'project': project}
    if a.out:
        json.dump(res, open(a.out, 'w'), indent=1)
    print('INSTANCE=%s ZONE=%s IP=%s' % (a.instance, zone, ip))
    return 0


if __name__ == '__main__':
    sys.exit(main())
