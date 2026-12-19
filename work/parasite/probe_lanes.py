#!/usr/bin/env python3
import json, os, time, urllib.request, urllib.error

def post(url, payload, headers):
    req = urllib.request.Request(url, data=json.dumps(payload).encode(), headers=headers)
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=60) as r:
            body = r.read().decode('utf-8', 'replace')
        return 200, time.time() - t0, body[:400]
    except urllib.error.HTTPError as e:
        return e.code, time.time() - t0, e.read().decode('utf-8', 'replace')[:300]
    except Exception as e:
        return -1, time.time() - t0, str(e)[:200]

P = "Reply with exactly: OK"
res = {}
k = os.environ.get('MEGADAEMON_LLM_GROQ', '')
res['groq'] = post('https://api.groq.com/openai/v1/chat/completions',
    {'model': 'openai/gpt-oss-120b', 'messages': [{'role': 'user', 'content': P}], 'temperature': 0.1, 'max_tokens': 2048},
    {'Content-Type': 'application/json', 'Authorization': 'Bearer ' + k})
k = os.environ.get('MEGADAEMON_LLM_NVIDIA', '')
res['nvidia'] = post('https://integrate.api.nvidia.com/v1/chat/completions',
    {'model': 'nvidia/nemotron-3.5-lightning-30b-a3b', 'messages': [{'role': 'user', 'content': P}], 'temperature': 0.1, 'max_tokens': 2048},
    {'Content-Type': 'application/json', 'Authorization': 'Bearer ' + k})
k = os.environ.get('MEGADAEMON_LLM_COHERE', '')
res['cohere'] = post('https://api.cohere.com/v2/chat',
    {'model': 'command-a-03-2025', 'messages': [{'role': 'user', 'content': P}], 'temperature': 0.1, 'max_tokens': 2048},
    {'Content-Type': 'application/json', 'Authorization': 'Bearer ' + k})
k = os.environ.get('MEGADAEMON_LLM_GEMINI', '')
res['gemini'] = post('https://generativelanguage.googleapis.com/v1beta/models/gemini-3.5-flash-lite:generateContent',
    {'contents': [{'parts': [{'text': P}]}], 'generationConfig': {'temperature': 0.1, 'maxOutputTokens': 2048}},
    {'Content-Type': 'application/json', 'x-goog-api-key': k})
for kk, v in res.items():
    print(kk, v[0], '%.2fs' % v[1], v[2].replace('\n', ' ')[:220])
