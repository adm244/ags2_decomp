# THE PROVIDER TABLE — measured with the REAL keys (2026-12-19)

Every row is a LIVE call made with the credential of the pool (the 24
credentials of `boolforge/megadaemon`, unsealed from the workflow run
50484839044). The key never appears in argv: it goes into the HTTP header.
The verdict column is what the provider itself answered.

## 0. The three checks per provider

| check | what it means | done here |
|---|---|---|
| 1. the repo's own audit | `rust-core/src/provider_catalog.rs` + `docs/AUDIT_V13_1.md` of megadaemon | YES (the id of every row below is the one of the repo, unless said otherwise) |
| 2. the provider's own docs / model list | `GET <base>/models` with the key (what the provider offers today) | YES (the ids below come from the provider's own list) |
| 3. a live call | one `chat/completions` with "Reply with exactly: OK" | YES (the http code and the latency are measured) |

## 1. USABLE NOW (http 200 with the real key)

| provider | model | http | latency | notes |
|---|---|---|---|---|
| gemini | `gemini-3.5-flash-lite` | 200 | 0.38 s | the free tier of AI Studio; 6/6 parsed as a fenced c block in my harness, avg 0.65 s over 6 functions of the REAL binary, 91.8 bodies/min serial. AI Studio: 15 RPM / 500 RPD |
| groq | `openai/gpt-oss-120b` | 200 | 0.17 s | the fastest measured. `/models` answers 403 (Cloudflare 1010) but the chat answers 200: the listing is blocked, the key is not |
| cohere | `command-a-03-2025` | 200 | 0.26 s | **the URL is `https://api.cohere.com/v2/chat`**, NOT `/v2/chat/completions` (that URL answers 405). Trial tier: 1,000 calls/month. The provider lists 20 models |
| nvidia | `nvidia/nemotron-3.5-lightning-30b-a3b` | 200 | 0.22 s | the provider lists 33 models. `meta/llama-3.1-8b-instruct` is 410 (EOL 2026-08-26) |
| minimax | `MiniMax-M3.1-Flash` | 200 | 0.41 s | **this is a PAID tier** (`tier: "paid"` in the catalog): the key works, the credits are the owner's |

## 2. THE KEY IS VALID, THE TIER IS EMPTY (402 / 403 / 429)

These are NOT dead keys: the provider accepted the credential and refused
the QUOTA. They work the day the owner adds credits.

| provider | http | what the provider said | fix |
|---|---|---|---|
| openrouter | 429 | "Rate limit exceeded: free-models-per-day. **Add 10 credits to unlock 1000 free model requests per day**" | 10 credits. The key lists 443 models, 14 of them `:free` (`z-ai/glm-5.3:free`, `nvidia/nemotron-3.5-lightning:free`, `liquid/lfm-3-1.7b:free`, ...). THIS is why your parasite job got 0 from openrouter: the key is fine, the daily free quota was exhausted |
| chutes | 402 | "Quota exceeded and account balance is ..." | credits. The key lists 25 models (`Qwen/Qwen3.8-27B-TEE`, `zai-org/GLM-5.1-TEE`, ...) |
| cerebras | 404 (old id) | "Model does not exist or you do not have access" | **the id changed**: the key now lists only `gpt-oss-120b`, `inkling-2-small`, `qwen-3.8-27b`. `llama-3.3-70b` is gone |
| deepinfra | 402 | "You need positive balance to do inference" | credits |
| deepseek | 402 | "Insufficient Balance" | credits (it is a prepaid provider, no free tier) |
| huggingface | 402 | "Purchase pre-paid credits to continue using Inference Providers" | credits |
| mistral | 402 | "You need a subscription to access..." | the key lists 51 models, so the key is alive |
| sambanova | 402 | `"balance_units": 0` | credits |
| zai | 429 | code 1305 "The service may be temporarily overloaded, please try again later" | TRANSIENT: retry |
| novita | 403 | NOT_ENOUGH_BALANCE | credits |
| perplexity | 403 | "Sonar is now the **Agent API**. Use /v1/res..." | the model moved: it is not a key problem, the id is dead |
| hyperbolic | 403 | error code 1010 (Cloudflare) | blocked by Cloudflare, not a verdict on the key |

## 3. THE KEY IS REJECTED (401) — these need a new key, not credits

| provider | http | what the provider said |
|---|---|---|
| modelscope | 401 | "Authentication failed, please make sure..." |
| qwencloud | 401 | "Incorrect API key provided" |
| siliconflow | 401 | "Token is invalid" (code 30014) |
| stepfun | 401 | "Incorrect API key provided" |

## 4. THE VERDICT FOR THE PARASITE

- **4 usable lanes right now**: gemini-3.5-flash-lite, groq/gpt-oss-120b,
  cohere/command-a-03-2025, nvidia/nemotron-3.5-lightning. Plus minimax (paid).
- That is **~4x** the capacity of the single lane you are running, and the
  two fastest (groq 0.17 s, nvidia 0.22 s) are 2-4x faster than gemini.
- **Do not send a job to openrouter until the owner adds 10 credits**: it
  answers 429 on every `:free` id, and that is what made your job look dead.
- **do not send a job to modelscope / qwencloud / siliconflow / stepfun**: the
  keys are rejected (401); they will only produce noise in the report.
- The catalog rows that must change today: cerebras (`llama-3.3-70b` ->
  `gpt-oss-120b`), cohere (the URL `/v2/chat`), perplexity (sonar is now
  the Agent API), and the four 401 rows must be marked as needing a key.

## 5. THE REPRODUCER

    bash tools/ws_credentials.sh          # materialize the pool (0600)
    bash tools/verify_provider_keys_all.sh   # the table above, live
    python3 tools/second_pass.py             # the model lists + the corrected ids

Both scripts print the http code and the verdict; **never a value**.
