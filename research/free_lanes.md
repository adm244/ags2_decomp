# Free and keyless LLM lanes — measured 2026-12-20

Scope: every pooled LLM credential re-tested with a real minimal completion, plus every
free/keyless provider reachable from this sandbox. Every status below is an HTTP status
from the provider; the credentials are read from `/workspace/.pool/credentials.json` in
memory and are never printed, logged or written to the tree.

No provider account or payment method was created.

## Control probes (run before believing any probe)

| control | result |
|---|---|
| `https://api.groq.com:9443/` (closed port, TLS) | `URLError: TLS/SSL connection has been closed (EOF)`, ~10 s, no HTTP response |
| `https://generativelanguage.googleapis.com:9443/` (closed port, TLS) | same TLS EOF, ~10 s |
| `https://no-such-host-zzz-4711.example.invalid/` | `URLError: Name or service not known` |
| `https://api.groq.com/openai/v1/models` with no key | `401` real JSON body |

So a 200/401/402/429 below is a real answer from the provider, not a sandbox stub.
User-Agent on every request: Chrome 124 (Cloudflare answers 403/1010 to urllib's default).

## Working lanes (HTTP 200 with generated text)

| lane | endpoint | auth | models that answered | limit measured | system prompt |
|---|---|---|---|---|---|
| groq | `https://api.groq.com/openai/v1/chat/completions` | pool `MEGADAEMON_LLM_GROQ` (Bearer) | `openai/gpt-oss-120b`, `openai/gpt-oss-20b`, `qwen/qwen3.8-27b` | headers: `x-ratelimit-limit-requests: 100`, `x-ratelimit-limit-tokens: 8000`, reset 5h45m–7h12m; docs 10 RPM / 100 RPD / 8K TPM per model; 4/4 at 1 s | yes: system role obeyed (BANANA) |
| cerebras | `https://api.cerebras.ai/v1/chat/completions` | pool `MEGADAEMON_LLM_CEREBRAS` (Bearer) | `qwen-3.8-27b`, `gpt-oss-120b`, `inkling-2-small` | headers: 450 RPM / 150,000 TPM / 648,000 RPD; 4/4 at 1 s; `llama-3.3-70b` is 404 | yes: `gpt-oss-120b`, `qwen-3.8-27b` honoured BANANA |
| openrouter | `https://openrouter.ai/api/v1/chat/completions` | pool `OPENROUTER_API_KEY` (and `MEGADAEMON_LLM_OPENROUTER`, a different key, also 200) | `nvidia/nemotron-3.5-lightning:free`, `nvidia/nemotron-3.5-super-vl:free`, `nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free`, `recursive/flint-v1.1:free`, `~recursive/flint-latest:free` | docs: 20 RPM for `:free`, 50 RPD under $10 credits (1000 RPD from $10); 4/4 at 1 s | yes: `recursive/flint-v1.1:free` honoured BANANA; nemotron accepts the role but reasons first |
| gemini | `https://generativelanguage.googleapis.com/v1beta/models/gemini-3.1-flash-lite:generateContent` | pool `MEGADAEMON_LLM_GEMINI` (`x-goog-api-key`) | `gemini-3.1-flash-lite` | AI Studio free tier 15 RPM / 500 RPD per model (measured previously). `gemini-3.5-flash-lite`: 200 once then 429 quota; `gemini-flash-lite-latest` 429; `gemini-2.5-flash-lite` 404 (closed to new users); `gemma-4-31b-it` 503 | yes: `systemInstruction` obeyed (BANANA) |
| minimax | `https://api.minimax.io/v1/chat/completions` | pool `MEGADAEMON_LLM_MINIMAX` (Bearer) | `MiniMax-M3.1-Flash` | no rate headers; 4/4 at 1 s; **PAID tier** (the credits are the owner's) | yes (BANANA) |
| nvidia | `https://integrate.api.nvidia.com/v1/chat/completions` | pool `MEGADAEMON_LLM_NVIDIA` (Bearer) | `nvidia/nemotron-3.5-lightning-30b-a3b` | no headers; 3 of 4 at 1 s (one transient 429); `google/gemma-3-12b-it` 404 | yes with `max_tokens >= 1024` (reasoning pass first: 388–3993 reasoning chars) |
| zai | `https://api.z.ai/api/paas/v4/chat/completions` | pool `MEGADAEMON_LLM_ZAI` (Bearer) | `glm-4.7-flash` | no headers; 4/4 at 1 s in one window, then 429 code 1305 "temporarily overloaded" twice. `glm-4.7`, `glm-4.5-air`, `glm-5-turbo` are 429 code 1113 "Insufficient balance" | accepted (200 with system role); content empty in the overloaded window |
| pollinations | `https://text.pollinations.ai/openai` | **keyless** (no Authorization header) | `openai-fast` (also `openai`, `gpt-oss`) | keyless anonymous tier: **1 reply every 45 s per network** (402 FREE_LIMIT); catalog lists only `openai-fast` (tier `anonymous`); FLAKY 200/400 | not confirmed (user-only only) |

### Pollinations notes (keyless, but FLAKY today)

- `GET https://text.pollinations.ai/models` returns one entry today:
  `{"name":"openai-fast","description":"GPT-6 Luna, no reasoning (Azure)","reasoning":true,
  "tier":"anonymous","aliases":["openai","gpt-oss","gpt-oss-20b","ovh-reasoning"],"tools":true}`.
- The request body MUST carry a `model` field. `openai-fast`, `openai` and `gpt-oss`
  answered 200 (content `OK`); `gpt-oss-20b` answered 400; a body with no `model` produced
  `400 {"success":false,"error":{"message":"Invalid model or alias: \"openai/gpt-6-luna:classic\". Must be a valid model name or alias.","code":"BAD_REQUEST"}}`.
- That same 400 also hits valid aliases intermittently: 200s were returned at ~01:55 UTC, then
  six consecutive `openai-fast` calls from 02:14 to 02:17 UTC (user-only, long prompt and
  system-role) all returned the 400, while a parallel mini-burst at 02:16 returned 200 for
  `openai-fast`, `openai` and `gpt-oss`. Treat the lane as best-effort.
- Free limit, verbatim from a 402: `{"status":402,"success":false,"error":{"code":"FREE_LIMIT",
  "message":"Free limit reached: 1 reply every 45 seconds per network. Retry after 4s, or get unlimited..."}}`.
- `https://gen.pollinations.ai/v1/chat/completions` (keyless) answered
  `401 {"code":"UNAUTHORIZED","message":"A valid API key is required. Get one at https://enter.pollinations.ai/keys..."}`;
  its catalog is `GET https://gen.pollinations.ai/models?free=true` (per_user_rpm 20).
- System-role support could not be confirmed (every system-role call landed in the 400/402
  window); the 200s were all user-only. The drafter posts user-only, so that is fine.

### Response shapes (redacted evidence)

- OpenAI-compatible (groq, cerebras, openrouter, minimax, nvidia, zai, pollinations):
  top-level keys `id, object, created, model, choices, usage`; text at
  `choices[0].message.content`; reasoning models add `choices[0].message.reasoning_content`.
  Pollinations also returns `"model":"gpt-6-luna-classic"` and id `pllns_...`.
- Gemini: `{"candidates":[{"content":{"parts":[{"text":"OK"}]},"finishReason":"STOP"}],"usageMetadata":{...}}`.
- Groq with gpt-oss: `choices[0].message` = `{"role":"assistant","content":"OK","reasoning_content":"..."}`.
- Cerebras gpt-oss-120b: `choices[0].message` has `content` + `reasoning_content` (238 chars at max_tokens 256).
- Nvidia nemotron: `choices[0].message.content` is empty until enough `max_tokens` is given;
  at 1024 tokens it returned `OK` (finish_reason stop, 388 reasoning chars).

## Failed (with the status that was returned)

| provider | endpoint | auth | result |
|---|---|---|---|
| cohere | `https://api.cohere.com/v2/chat` | pool `MEGADAEMON_LLM_COHERE` | **429** `{"id":"...","message":"You are using a Trial key, which is limited to 1000 API calls / month..."}` — monthly cap spent; models list 200 (40 ids) |
| chutes | `https://llm.chutes.ai/v1/chat/completions` | pool `MEGADAEMON_LLM_CHUTES` | **402** `{"message":"Quota exceeded and account balance is $0.0..."}`; list 200 (25 ids) |
| deepinfra | `https://api.deepinfra.com/v1/openai/chat/completions` | pool `MEGADAEMON_LLM_DEEPINFRA` | **402** `"You need positive balance to do inference..."`; list 200 (164 ids) |
| deepseek | `https://api.deepseek.com/v1/chat/completions` | pool `MEGADAEMON_LLM_DEEPSEEK` | **402** `insufficient_balance_error`; list 200 (2 ids) |
| huggingface | `https://router.huggingface.co/v1/chat/completions` | pool `MEGADAEMON_LLM_HUGGINGFACE` | **401** `Invalid username or password.`; `GET https://huggingface.co/api/whoami-v2` also **401** — the token itself is dead; list 200 (109 ids) |
| mistral | `https://api.mistral.ai/v1/chat/completions` | pool `MEGADAEMON_LLM_MISTRAL` | **402** `billing_no_api_budget_configured` on `mistral-small-latest`, `open-mistral-nemo`, `ministral-8b-latest`, `codestral-latest`; list 200 (51 ids) |
| sambanova | `https://api.sambanova.ai/v1/chat/completions` | pool `MEGADAEMON_LLM_SAMBANOVA` | **402** `PAYMENT_METHOD_REQUIRED`; list 200 (4 ids) |
| novita | `https://api.novita.ai/v3/openai/chat/completions` | pool `MEGADAEMON_LLM_NOVITA` | **403** `not enough balance`; headers `x-ratelimit-limit-requests: 50` |
| perplexity | `https://api.perplexity.ai/chat/completions` | pool `MEGADAEMON_LLM_PERPLEXITY` | **403** `"Sonar is now the Agent API. Use /v1/responses..."` (list path 404) |
| hyperbolic | `https://api.hyperbolic.xyz/v1/chat/completions` | pool `MEGADAEMON_LLM_HYPERBOLIC` | **401** `Could not validate credentials` (list 401); model 404 `decommissioned` |
| modelscope | `https://api-inference.modelscope.cn/v1/chat/completions` | pool `MEGADAEMON_LLM_MODELSCOPE` | **401** `Authentication failed`; list 200 (43 ids) |
| qwencloud | `https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions` | pool `MEGADAEMON_LLM_QWENCLOUD` | **401** `invalid_api_key` |
| siliconflow | `https://api.siliconflow.cn/v1/chat/completions` | pool `MEGADAEMON_LLM_SILICONFLOW` | **401** `Token is invalid.` |
| stepfun | `https://api.stepfun.com/v1/chat/completions` | pool `MEGADAEMON_LLM_STEPFUN` | **401** `Incorrect API key provided` |
| ovhcloud (keyless) | `https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions` | keyless | **429** `API rate limit exceeded` on `gpt-oss-120b`, `Qwen3.8-27B`, `Qwen3.5-9B`; `retry-after: 1029432` s; list 200 (33 ids) |
| api.airforce (keyless) | `https://api.airforce/v1/chat/completions` | keyless | **401** `Missing Authorization` on the free-tier ids (`gpt-oss-20b`, `kimi-k2.7-code`, `ministral-8b-latest`) and **402** on `glm-5.3`; `kimi-k2.7-code` occasionally 429 "Global rate limit exceeded (1 requests per second)" |
| llm7 | `https://api.llm7.io/v1/chat/completions` | keyless | **401** `missing_api_key`; list 200 (91 ids) |
| pollinations gen | `https://gen.pollinations.ai/v1/chat/completions` | keyless | **401** `UNAUTHORIZED` (needs a dashboard key) |
| together | `https://api.together.xyz/v1/chat/completions` | no key | **401** `Missing API key...` (no key in the pool) |
| fireworks | `https://api.fireworks.ai/inference/v1/chat/completions` | no key | **404** `Model not found, inaccessible, and/or not deployed` (no key in the pool) |
| cloudflare-workers-ai | `https://api.cloudflare.com/client/v4/accounts/<id>/ai/v1/chat/completions` | no account id/token | **401** `{"code":10000,"message":"Authentication error"}` |
| github-models | `https://models.github.ai/inference/chat/completions` | none | **200 `text/plain "OK\\r\\n"` for ANY model id** (bogus/does-not-exist included) and for `/models`; response time 0.07 s and no JSON. This is a sandbox stub, NOT an inference endpoint — do not add it. |
| groq (no key) | `https://api.groq.com/openai/v1/chat/completions` | none | **401** `Invalid API Key` (expected) |
| gemini (no key) | `https://generativelanguage.googleapis.com/v1beta/models/gemini-3.1-flash-lite:generateContent` | none | **403** `Permission denied on the service` (expected) |

Notes on the ones that look like "were fine yesterday":
- The 2026-12-19 `do_not_use` entries for **openrouter** and **cerebras** are no longer true:
  openrouter free models answered 200 and cerebras answered 200 on all three listed models.
- **gemini** `gemini-3.5-flash-lite` is still quota-spent; another model on the same key
  (`gemini-3.1-flash-lite`) answered 200.
- **zai** works but alternates 200 / 429 code 1305 (transient overload, not a balance problem).
- The pooled **huggingface** token went from 402 (no credit) to 401 (dead token).

## Needs the owner (no account or card was created)

| provider | signup URL | what the free tier gives (per the provider's own page) |
|---|---|---|
| Cloudflare Workers AI | https://dash.cloudflare.com/sign-up | Workers Free plan: 10,000 Neurons/day, resets 00:00 UTC; paid $0.011 per 1,000 Neurons beyond that; no card stated for the free plan |
| Together | https://api.together.ai/ | pricing page lists one free model (Ternary Bonsai 27B); no free-credit amount stated |
| Fireworks | https://app.fireworks.ai/signup | prepaid credits only; no free inference credit or RPM listed (a free fine-tuning promo is listed) |
| api.airforce | https://api.airforce/signup/ | $0/month: 1 RPM, 1,000 requests/day, free-tier models (e.g. `gpt-oss-20b`, `kimi-k2.7-code`) |
| Pollinations (gen API) | https://enter.pollinations.ai/keys | free models listed at `/models?free=true` with `per_user_rpm: 20`; the classic text endpoint stays keyless at 1 reply / 45 s |
| HuggingFace (reissue token) | https://huggingface.co/settings/tokens | the pooled token is dead (401 whoami); free inference credits were removed 2026-10-15 per the MegaDaemon catalog |
| Mistral | https://console.mistral.ai | no free API allowance; API answers 402 until prepaid credits or a Pro/Team plan |
| SambaNova | https://cloud.sambanova.ai/plans/billing | a payment method is required before any call (402 PAYMENT_METHOD_REQUIRED) |
| Cohere (upgrade or wait) | https://dashboard.cohere.com/api-keys | Trial key: 1,000 API calls/month, currently exhausted |
| Chutes | https://chutes.ai | needs balance (402, balance $0.0) |
| DeepInfra | https://deepinfra.com/dash | needs a positive balance (402) |
| DeepSeek | https://platform.deepseek.com | prepaid only, no free tier (402) |
| Novita | https://novita.ai/billing | needs balance (403 NOT_ENOUGH_BALANCE) |
| SiliconFlow | https://cloud.siliconflow.cn | the pooled key is rejected (401) |
| ModelScope | https://modelscope.cn | the pooled token is rejected (401) |
| QwenCloud (Alibaba) | https://bailian.console.aliyun.com | the pooled key is rejected (401) |
| StepFun | https://platform.stepfun.com | the pooled key is rejected (401) |
| Hyperbolic | https://app.hyperbolic.xyz | the pooled key is rejected (401); the model is decommissioned (404) |
| Perplexity | https://www.perplexity.ai/account/api | Sonar moved to the Agent API (`/v1/responses`); the pooled key answers 403 on `/v1/chat/completions` |
| OVHcloud | https://endpoints.ai.cloud.ovh.net | the keyless endpoint answers 429 with a ~12-day retry-after; an OVH key would lift the anonymous limit |
| llm7 | https://llm7.io | the gateway now answers 401 `missing_api_key` |
| MiniMax | https://platform.minimax.io | PAID: the pooled key answers 200 and the credits are the owner's |

## Harness

- Scripts live in `/workspace/scratch/free/` (`probe_all.py`, `probe2.py` … `probe7.py`,
  `poll_final.py`); raw results in `probe_results.json`, `probe2.json` … `probe7.json`.
  They read the pool from `/workspace/.pool/credentials.json` in memory and redact the
  key values and known key prefixes before printing.
- `research/lanes.json` holds the roster in the existing schema (8 usable, the failures in
  `do_not_use`, `needs_the_owner` added).

```python
# minimal completion used for every probe
{"model": <id>, "messages": [{"role": "user", "content": "Reply with exactly: OK"}], "max_tokens": 16}
# system-prompt probe
system: "You are a test harness. Reply with exactly the single word BANANA and nothing else."
user:   "What is 2+2? Reply with one short word."
```
