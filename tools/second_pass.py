#!/usr/bin/env python3
"""second_pass.py - the providers whose first verdict was ambiguous.

It reads the pool (0600) and prints, for each case: the model ids the provider
itself lists, and one live chat call with an id taken from that list. The key
never leaves the process: it goes into the HTTP header, never into argv.
"""
import json, sys, time, urllib.error, urllib.request

POOL = '/workspace/.pool/credentials.json'
KEYS = json.load(open(POOL))

def get(url, key, hdr='Authorization'):
    req = urllib.request.Request(url, headers={hdr: ('Bearer ' + key) if hdr == 'Authorization' else key, 'Content-Type': 'application/json'})
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return r.status, r.read().decode('utf-8', 'replace'), time.time() - t0
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode('utf-8', 'replace'), time.time() - t0
    except Exception as e:
        return 0, repr(e), time.time() - t0

def chat(url, key, model, hdr='Authorization'):
    body = json.dumps({'model': model, 'messages': [{'role': 'user', 'content': 'Reply with exactly: OK'}], 'max_tokens': 8}).encode()
    req = urllib.request.Request(url, data=body, headers={hdr: ('Bearer ' + key) if hdr == 'Authorization' else key, 'Content-Type': 'application/json'})
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=45) as r:
            return r.status, r.read().decode('utf-8', 'replace'), time.time() - t0
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode('utf-8', 'replace'), time.time() - t0
    except Exception as e:
        return 0, repr(e), time.time() - t0

def model_ids(url, key, hdr='Authorization'):
    code, body, dt = get(url, key, hdr)
    try:
        data = json.loads(body)
    except Exception:
        return code, [], body[:120]
    ids = []
    if isinstance(data, dict):
        for kk in ('data', 'models'):
            for m in (data.get(kk) or []):
                if isinstance(m, dict):
                    v = m.get('id') or m.get('name')
                    if v: ids.append(v)
    return code, ids, ''

print('=== the models the provider itself lists (the id must come from here) ===')
for name, url, keyvar, hdr in [
    ('cohere', 'https://api.cohere.com/v1/models', 'MEGADAEMON_LLM_COHERE', 'Authorization'),
    ('cerebras', 'https://api.cerebras.ai/v1/models', 'MEGADAEMON_LLM_CEREBRAS', 'Authorization'),
    ('hyperbolic', 'https://api.hyperbolic.xyz/v1/models', 'MEGADAEMON_LLM_HYPERBOLIC', 'Authorization'),
    ('chutes', 'https://llm.chutes.ai/v1/models', 'MEGADAEMON_LLM_CHUTES', 'Authorization'),
    ('openrouter', 'https://openrouter.ai/api/v1/models', 'OPENROUTER_API_KEY', 'Authorization'),
    ('groq', 'https://api.groq.com/openai/v1/models', 'MEGADAEMON_LLM_GROQ', 'Authorization'),
    ('nvidia', 'https://integrate.api.nvidia.com/v1/models', 'MEGADAEMON_LLM_NVIDIA', 'Authorization'),
    ('mistral', 'https://api.mistral.ai/v1/models', 'MEGADAEMON_LLM_MISTRAL', 'Authorization'),
]:
    key = KEYS.get(keyvar)
    if not key:
        print('%-11s NO KEY' % name); continue
    code, ids, raw = model_ids(url, key, hdr)
    free = [i for i in ids if ':free' in i or 'free' in i.lower()]
    print('%-11s http=%-4s ids=%-4s %s' % (name, code, len(ids), (', '.join(ids[:10]) or raw)[:150]))
    if free:
        print('            free-looking: ' + ', '.join(free[:12]))

print()
print('=== the live call with a corrected id ===')
for name, url, model, keyvar, hdr in [
    ('cohere', 'https://api.cohere.com/v2/chat', 'command-a-03-2025', 'MEGADAEMON_LLM_COHERE', 'Authorization'),
    ('cohere2', 'https://api.cohere.com/v2/chat', 'command-r-plus', 'MEGADAEMON_LLM_COHERE', 'Authorization'),
    ('zai', 'https://api.z.ai/api/paas/v4/chat/completions', 'glm-4.7-flash', 'MEGADAEMON_LLM_ZAI', 'Authorization'),
    ('openrouter', 'https://openrouter.ai/api/v1/chat/completions', 'z-ai/glm-5.3:free', 'OPENROUTER_API_KEY', 'Authorization'),
    ('openrouter2', 'https://openrouter.ai/api/v1/chat/completions', 'deepseek/deepseek-r1-0528:free', 'OPENROUTER_API_KEY', 'Authorization'),
    ('groq', 'https://api.groq.com/openai/v1/chat/completions', 'qwen/qwen3-32b', 'MEGADAEMON_LLM_GROQ', 'Authorization'),
    ('nvidia', 'https://integrate.api.nvidia.com/v1/chat/completions', 'meta/llama-3.1-8b-instruct', 'MEGADAEMON_LLM_NVIDIA', 'Authorization'),
    ('minimax', 'https://api.minimax.io/v1/chat/completions', 'MiniMax-M3.1-Flash', 'MEGADAEMON_LLM_MINIMAX', 'Authorization'),
]:
    key = KEYS.get(keyvar)
    if not key:
        print('%-11s NO KEY' % name); continue
    code, body, dt = chat(url, key, model, hdr)
    print('%-11s %-30s http=%-4s t=%.2fs %s' % (name, model, code, dt, body[:150].replace(chr(10), ' ')))
