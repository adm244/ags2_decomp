import base64
import json
import os
import urllib.request

TOKEN = os.environ['GITHUB_TOKEN']


def api(url, method='GET', payload=None):
    data = json.dumps(payload).encode() if payload is not None else None
    req = urllib.request.Request(url, data=data, method=method, headers={
        'Authorization': 'Bearer ' + TOKEN,
        'Accept': 'application/vnd.github+json',
        'Content-Type': 'application/json',
    })
    try:
        with urllib.request.urlopen(req, timeout=60) as r:
            return r.status, json.loads(r.read().decode() or '{}')
    except Exception as e:
        body = ''
        if hasattr(e, 'read'):
            try:
                body = e.read().decode('utf-8', 'replace')[:400]
            except Exception:
                pass
        return getattr(e, 'code', -1), body or str(e)


PROVIDERS = [
    'GEMINI', 'OPENROUTER', 'GROQ', 'SAMBANOVA', 'NVIDIA', 'MISTRAL', 'ZAI',
    'CHUTES', 'DEEPINFRA', 'NOVITA', 'MODELSCOPE', 'HUGGINGFACE',
    'SILICONFLOW', 'HYPERBOLIC', 'QWENCLOUD', 'STEPFUN', 'PERPLEXITY',
    'CEREBRAS', 'MINIMAX', 'COHERE', 'DEEPSEEK',
]

env_lines = []
for p in PROVIDERS:
    if p == 'OPENROUTER':
        env_lines.append('      OPENROUTER_API_KEY: ${{ secrets.OPENROUTER_API_KEY }}')
    else:
        env_lines.append('      MEGADAEMON_LLM_%s: ${{ secrets.MEGADAEMON_LLM_%s }}' % (p, p))
env_block = '\n'.join(env_lines)

JOB = '''

  # ---------------------------------------------------------------------
  # AGS 2.06: the free LLMs draft the C bodies of the engine.
  #
  # The LLM is a DRAFTER ONLY. Nothing produced here is trusted: every draft
  # must still survive a DJGPP GCC 2.8.1 build and a normalized-instruction
  # diff against the original image before it may enter src/.
  #
  # TRAP (measured): the secrets context is NOT available in a step if: - the
  # whole workflow stops parsing and the run ends with ZERO jobs. Keys travel
  # in env: only.
  # ---------------------------------------------------------------------
  ags-parasite:
    name: the free LLMs draft the AGS 2.06 bodies
    runs-on: ubuntu-latest
    timeout-minutes: 75
    env:
%s
    steps:
      - name: 'binutils for objdump'
        run: |
          set -u -o pipefail
          sudo apt-get update -qq
          sudo apt-get install -y -qq binutils >/dev/null
          objdump --version | head -1
      - name: 'the AGS repository (public, branch pre250)'
        run: |
          set -u -o pipefail
          git clone --depth 1 --branch pre250 \
            https://github.com/boolforge/ags2_decomp.git /tmp/ags
          ls -l /tmp/ags/ags206/orig/ac.coff
      - name: 'the free LLMs write the bodies'
        env:
          BUDGET: ${{ inputs.budget }}
          WORKERS: ${{ inputs.workers }}
        run: |
          set -u -o pipefail
          BUDGET=${BUDGET:-1500}
          WORKERS=${WORKERS:-4}
          python3 /tmp/ags/tools/parasite_ci.py \
            --coff /tmp/ags/ags206/orig/ac.coff \
            --manifest /tmp/ags/ags206/parasite_manifest.json \
            --out /tmp/drafts \
            --budget "$BUDGET" \
            --workers "$WORKERS"
      - name: 'verify the provider keys (no key is ever printed)'
        run: |
          set -u -o pipefail
          cp /tmp/ags/tools/verify_provider_keys.sh /tmp/verify.sh || exit 0
          bash /tmp/verify.sh || true
      - name: 'the drafts'
        if: always()
        uses: actions/upload-artifact@v4
        with:
          name: ags-parasite-drafts
          path: /tmp/drafts
          if-no-files-found: warn
''' % env_block

status, d = api('https://api.github.com/repos/boolforge/megadaemon/contents/.github/workflows/port-parasite.yml?ref=main')
if status != 200:
    raise SystemExit('cannot read workflow: %s %s' % (status, d))

sha = d['sha']
content = base64.b64decode(d['content']).decode()
if 'ags-parasite:' in content:
    raise SystemExit('job already present - not modifying again')

new = content.rstrip('\n') + '\n' + JOB
payload = {
    'message': 'port-parasite: add the AGS 2.06 drafting job (drafter only, oracle unchanged)',
    'content': base64.b64encode(new.encode()).decode(),
    'sha': sha,
    'branch': 'main',
}
st, res = api('https://api.github.com/repos/boolforge/megadaemon/contents/.github/workflows/port-parasite.yml',
              method='PUT', payload=payload)
print('PUT status:', st)
if st not in (200, 201):
    print(str(res)[:600])
else:
    print('commit:', res.get('commit', {}).get('sha', '')[:12])
