# The parasitic strategy — the recipe, with the numbers

Measured live on **2026-12-19** from the dev sandbox, against a **real** binary
(`boolforge/ags2_decomp:ags205/orig/ac.coff`, objdump reads it as `pe-i386`).
Every number below is a measurement from that session unless it says "NOT MEASURED".
Control probe before every live call: `https://oai.invalid.example/v1/models` → `http=000 rc=6`,
`https://api.github.com/` → `200`.

---

## 0. Three corrections to your memory (do these first)

**(a) z.ai's free tier is GONE direct — it moved to OpenRouter.**
`https://docs.z.ai/guides/overview/pricing` today lists **no `$0` model at all**:
GLM-5.4 `$1.4/$4.4`, GLM-5.3-Flash `$0.15/$0.50`, GLM-5.2 `$1.4/$4.4`, GLM-4.7 `$0.6/$2.2`.
The model id `glm-4.5-flash` is not in the table any more. The free GLM exists today as
**`z-ai/glm-5.3:free` through OpenRouter** (price `0`, confirmed in the live model list).
"z.ai exposes glm-4.5-flash free, the other 12 answer 429" was true on 2026-12-17 and is
now stale. `api.z.ai/api/paas/v4/models` → `401 {"code":"1001","message":"Authentication
parameter not received in Header"}` (endpoint alive, no key in this environment).

**(b) The dev sandbox HAS egress now.** Measured today: `api.github.com` → 200,
`generativelanguage.googleapis.com` → 200, `openrouter.ai/api/v1/models` → 200,
`text.pollinations.ai` → 200. The "a CI runner has the egress the sandbox lacks" claim was
measured on 2026-12-17 **with `models.github.ai` as the example**, and that example is dead.
Do **not** build the CI workaround for this job — it is not needed.

**(c) `gemini-3.5-flash-lite` is the id that works** — exactly what you found.
`gemini-flash-latest` = 503, `gemini-2.5-flash` = 404 "no longer available to new users",
both confirmed independently here. Note the repo catalog is stale on this id:
`docs/AUDIT_V13_1.md:132` says `gemini-3.8-flash`; that id does **not** exist in the live
`/v1beta/models` list.

---

## 1. PROVIDER ROSTER (every endpoint actually used)

| # | Provider | Base URL | Model id | Auth | Measured status (2026-12-19) |
|---|---|---|---|---|---|
| 1 | Google AI Studio | `https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent` | `gemini-3.5-flash-lite` | header `x-goog-api-key: $GEMINI_API_KEY` | **200** ×8, 0.47–0.67 s |
| 1b | " | " | `gemini-flash-lite-latest` | " | **200**, 0.62 s |
| 1c | " | " | `gemini-3-flash-preview` | " | **200**, 4.80 s |
| 1d | " | " | `gemini-flash-latest` | " | **503** "high demand" ×3 + 1 read timeout (40 s) |
| 1e | " | " | `gemini-2.5-flash-lite` | " | **404** "no longer available to new users" |
| 1f | " | " | `gemini-2.5-flash` | " | **404** "no longer available to new users" (recommends `gemini-3.5-flash-lite`) |
| 1g | " | `GET https://generativelanguage.googleapis.com/v1beta/models` | — | header | **200**, 50 models |
| 2 | OpenRouter | `https://openrouter.ai/api/v1/models` | 14 `:free` ids (below) | none for the list; `Authorization: Bearer` for chat | **200**, 479 models, **14 `:free`, all price `0`** |
| 3 | z.ai (direct) | `https://api.z.ai/api/paas/v4/models` | — | `Authorization: Bearer` | **401** code 1001 (no key here) — and **no free model exists** |
| 4 | Pollinations | `https://text.pollinations.ai/openai` | `openai` | **none (zero-key)** | **200** on a tiny prompt (echoed model `gpt-6-luna-classic`); **402** `FREE_LIMIT` "1 reply every 45 seconds per network. Retry after 41s"; **400** "Invalid model or alias: `openai/gpt-6-luna:classic`" on the real prompt |
| 5 | OVHcloud free | `https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions` | `gpt-4o-mini` | none (zero-key) | **404** `model_not_found` — "The model `gpt-4o-mini` does not exist" |
| 6 | GitHub Models | `https://models.github.ai/models` | — | — | **200 with the 4-byte body `OK`** → **STUB**. Retired; the 200 is the trap. |

The 14 live zero-priced OpenRouter ids (verbatim from `/api/v1/models`):
`prime-intellect/intellect-4:free`, `scaledown/toolcall-fast:free`, `scaledown/toolcall:free`,
`~recursive/flint-latest:free`, `recursive/flint-v1.1:free`, `liquid/lfm-3-1.7b:free`,
`nvidia/nemotron-3.5-super-vl:free`, `~z-ai/glm-latest:free`, `z-ai/glm-5.3:free`,
`nvidia/nemotron-3.5-lightning:free` (+4 more). Note the catalog id `openrouter/free`
(`AUDIT_V13_1.md:134`) is **not** among the `:free` ids — it is a router route, not a model.

**Worked earlier, dead/never worked:**
- `models.github.ai` — retired **2026-07-30** (`AUDIT_V13_1.md:150`, `:80` F25). Never usable.
- `minimax-m2.7` / `m2.5` — retired **2026-11-18** (`AUDIT_V13_1.md:149`).
- z.ai `glm-4.5-flash` free — free on 2026-12-17, gone from the pricing table now.
- `gemini-3.8-flash` — catalog id (`AUDIT_V13_1.md:132`) that does not exist upstream.

---

## 2. THE THREE CHECKS, per provider

**First: `ags2_decomp` has no audit of its own.** Verified by API listing —
root = `.gitignore, LICENSE, README.md, STATUS.md, ags200..ags205, docs`;
`docs/` = **`BUILD.MD`, `GCC2_NOTES.md` only**. There is no `docs/AUDIT_*.md` and no
`docs/AGENTE.md` in that repo. The roster lives in **`boolforge/megadaemon`**, branch `main`:
`docs/AUDIT_V13_1.md` (311 lines, Spanish, marked HISTORICAL) and `docs/AGENTE.md`
(331 lines, marked CURRENT — the audit says so at its own header).

| provider | (a) repo audit, `file:line` | (b) provider docs URL | (c) live call | passes all 3? |
|---|---|---|---|---|
| `gemini-3.5-flash-lite` | `AUDIT_V13_1.md:132` — catalog entry `google-ai-studio`, "free, sin tarjeta" (id in the row is the stale `gemini-3.8-flash`) | `https://ai.google.dev/gemini-api/docs/rate-limits` (fetch failed for me) → id verified against the live `GET /v1beta/models` instead | 200 ×8, 0.47–0.67 s | **YES** (with the id corrected to `gemini-3.5-flash-lite`) |
| `gemini-flash-latest` | same row | same | 503 ×3 | NO |
| `gemini-2.5-flash(-lite)` | same row | same | 404 | NO |
| OpenRouter `:free` | `AUDIT_V13_1.md:134` — `openrouter-free` / `openrouter/free`, "free, 20 RPM / 50 RPD" | `https://openrouter.ai/docs/api-reference/limits` (402 credit / 403 budget / 429 rate; `GET /api/v1/key` → `limit_remaining`) and `https://openrouter.ai/docs/faq` (`:free` variant, "with its own rate limits") | 200, 14 zero-priced ids | **YES** (needs a key; the chat path NOT exercised — no key here) |
| z.ai direct | `AUDIT_V13_1.md:136` — `zai-glm-free` / `glm-4.7-flash`, "free (precio 0)" | `https://docs.z.ai/guides/overview/pricing` — **no $0 model listed** | 401 without key | **NO — the audit row is stale** |
| Pollinations | `AUDIT_V13_1.md:130` + `:158` — `pollinations-free`, `openai`, "zero-key" | — (not verified; docs not fetched) | 200 tiny / 402 FREE_LIMIT / 400 alias | **NO for bulk** |
| OVHcloud free | `AUDIT_V13_1.md:131` + `:158` — `ovhcloud-free`, `gpt-4o-mini`, "zero-key, anónimo (2 req/min)" | — | 404 `model_not_found` | **NO — stale model id** |
| GitHub Models | `AUDIT_V13_1.md:150` "SERVICIO RETIRADO el 2026-07-30"; `:80` F25 "servicio extinguido → sustituido por Groq/OpenRouter/Google" | — | 200 + `OK` (stub) | **NO — do not touch** |

**Failures I am stating plainly:** the OpenRouter **chat** path was never called (no key in
this environment) — only the model list; the Gemini docs page `ai.google.dev/.../rate-limits`
failed to load for me, so the id was verified against Google's **live** `/v1beta/models`
instead; Pollinations and OVH provider-docs pages were not verified.

---

## 3. THE PROMPT (literal, as sent)

No system role, no stop sequences, one user turn. JSON body:

```json
{
  "contents": [{"parts": [{"text": "<RULES>\n\nSYMBOL: <name>\nRANGE: <start>-<end>\nDISASSEMBLY:\n<objdump output>"}]}],
  "generationConfig": {"temperature": 0.2, "maxOutputTokens": 1200}
}
```

The `<RULES>` block, verbatim:

```
You are a decompiler for AGS 2.x (DJGPP DOS, GCC 2.8.1, Allegro 3.1).
Given the Intel-syntax disassembly of ONE function, reconstruct its C source.
The ';; ->' comments name the called function; an 'ext@' comment is a libc/Allegro call.
Hard rules:
1. Reply with EXACTLY one fenced code block tagged c containing the whole function.
2. No prose before or after the block.
3. Target C++98 as accepted by GCC 2.8.1: no nullptr, no auto, no range-for, no std::string, no long long, no >> in template args. Use int/char/unsigned short.
4. Keep the symbol name; do not invent names for locals (use a, b, tmp, res).
5. Reproduce every literal byte for byte.
6. No comments.
```

Header (key never in argv):

```bash
printf 'url = "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent"\nheader = "x-goog-api-key: %s"\nheader = "Content-Type: application/json"\n' \
  "$MODEL" "$GEMINI_API_KEY" > /tmp/g.cfg && chmod 600 /tmp/g.cfg
curl -s -K /tmp/g.cfg --max-time 40 --data @body.json -w '\nHTTP=%{http_code} t=%{time_total}s\n'
```

Two additions I would make to *your* prompt, both forced by measured failures:

1. **Inject the data-symbol map.** `wtextcolor` failed because the model invented a global
   for `ds:0xc1294`. Give it the Ghidra-exported data symbols and it will name them.
2. **Inject the version's idiom list** (quit strings, the `"| not ||"` idiom). You already
   did this and it is exactly what turned my 33 % first-shot into your "essentially exact".

---

## 4. PARSING LADDER + parse rates

Ladder actually used (in this order):

1. `re.search(r"\x60\x60\x60(?:c|cpp)?\n(.*?)\x60\x60\x60", txt, re.S)` → fenced `c` block.
2. fallback `re.search(r"\n\x60{3}(.*?)\x60{3}", txt, re.S)` → any fenced block.
3. fallback: raw text truncated at 800 chars, flagged `nofence` (treated as a **failure**).

| measurement | result |
|---|---|
| AGS probe, `gemini-3.5-flash-lite`, 6 real functions | **6/6** `fence`, 0 `nofence` |
| Rust port probe (2026-12-17 session) | **4/4** parsed as Rust, 4 bodies in 8.4 s |
| before/after delta of the ladder | **NOT MEASURED** — the fence rule was in the template from the first call, so there is no "before". The only non-parses I saw were HTTP error bodies (503), not format failures. |
| brace-matching / first-function-extraction / retry-on-unparseable | **NOT IMPLEMENTED** in my harness. I only used the fence regex. If you want a retry: on `nofence`, resend with rule 1 restated and `temperature` raised — but I never measured whether that helps. |

---

## 5. THROUGHPUT (measured, real functions)

6 consecutive parasite calls, `gemini-3.5-flash-lite`, **concurrency 1 (serial)**:

| metric | value |
|---|---|
| calls | 6 (all HTTP 200) |
| latency avg | **0.55 s** |
| latency median | **0.535 s** (0.47 / 0.50 / 0.53 / 0.54 / 0.57 / 0.67) |
| latency worst | 0.67 s |
| **throughput** | **≈ 110 bodies/min serial** (60 / 0.55) |
| prompt tokens / body | 302 – 697 (mean ≈ 495) |
| candidates tokens / body | 23 – 89 |
| 429 / 503 seen | 503 on `gemini-flash-latest` (3/3, the *other* id). **No 429 and no 503 on `gemini-3.5-flash-lite` at concurrency 1.** |
| concurrency actually used | **1 — NOT MEASURED above 1.** I never ran parallel calls, so I cannot tell you the 429 threshold for the free Google tier, and I have no measured backoff for it. |

Your own number (0.66–0.88 s) is consistent with this (mine averaged 0.55 s with a smaller
prompt: 302–697 tokens vs your idioms-larger one).

Semantic outcome of those 6 calls (the oracle question — see §11):

| function | what the model produced | verdict |
|---|---|---|
| `getshort` | `int getshort(int a){ short res; fread(&res,2,1,a); return res; }` | **correct** (the machine does exactly `fread(&res,2,1,f)` + `movsx` sign-extend) |
| `checkpassword` | `int checkpassword(){int a=0; return a;}` | **correct** |
| `wtextcolor` | `void wtextcolor(int a){ _wtextcolor = a; }` | wrong: invented a global, lost the Allegro call |
| `wsetscreen` | branch on `a==0` → `*(int*)0xd20e8` | partial: control flow right, symbol names wrong |
| `wsetrgb` | invented a `char *dst` parameter | wrong: invented a pointer, dropped the palette call |
| `wgetmode` | `*(int*)0xc1294=0xf00; ext@9f020(0x10,0xc1278,0xc1278);` | wrong: kept raw addresses, and emitted the unresolved callee as a function name |

**2/6 clearly right (33 %), 2/6 partial, 2/6 wrong. 0/2 correct on any function that calls
an external.**

---

## 6. QUOTA GUARDS

**In my own harness (measured):** Pollinations' own limit, enforced by its 402
(`FREE_LIMIT`, "1 reply every 45 seconds per network. Retry after 41s") → ≤ 1.3 bodies/min,
so Pollinations is unusable for bulk regardless of code.

**In the repo's production code** (this is where the real guards live — copy these, do not
reinvent them):

| guard | file:line | what it does |
|---|---|---|
| HTTP status discrimination | `AUDIT_V13_1.md:64` (F14) | `401/402/404/429` are distinguished instead of being parsed as an empty reply — this is exactly what lets you tell "quota" from "retired model" |
| retry + backoff | `AUDIT_V13_1.md:65` (F15), `:110` | **3 intentos con backoff** (was zero: one TCP RST killed the episode) |
| key never on disk | `AUDIT_V13_1.md:76` (F21) | native `ureq + rustls` client; the old path wrote the key to `/data/user/0/…/tmp/md_curl_*.cfg` |
| three-state circuit breaker | `AGENTE.md:133` | closed / open / half-open, exponential backoff, **measured** recovery window; the fallback chain ends in the local engine, so the swarm is never voiceless |
| hourly budget, not per-action | `AGENTE.md:122` | tokens and latency measured, price with its source; without a source the cost is `NO VERIFICADO` |
| pause on quota exhaustion | `AGENTE.md:235` → `rust-core/src/task_scheduler.rs:1047` `pausar_por_cuota` | pauses with the **reset time and the reason** |
| budget check | `AGENTE.md:287` → `voice_runtime.rs:159` `budget_available` | per-knob hourly budgets (`AGENTE.md:284`) |
| per-provider caps to respect | `AUDIT_V13_1.md:131`–`:134` | ovhcloud 2 req/min; groq 30 RPM / 1000 RPD; openrouter 20 RPM / 50 RPD; cloudflare 10k neurons/day |

What I would enforce in *your* parasite harness (small, ~20 lines): a token bucket per
provider id, a `Retry-After` reader on 429/402 (Pollinations sends it in the body, Google
in headers — **NOT MEASURED**, I never saw a 429 from Google), a cap of N bodies per run,
and a **circuit breaker per provider id** so a dead id (`gemini-flash-latest`) is skipped
after 2 consecutive failures instead of costing you a full timeout each time.

---

## 7. THE OWNER-COMPUTE TIER (OpenAI-shaped endpoint)

**Shape:** one descriptor — `(base_url, model, api_key_env)` — read from the environment at
call time. Env names I would standardize on:

```
LLM_BASE_URL=https://<host>/v1        # e.g. http://127.0.0.1:11434/v1 for Ollama
LLM_MODEL=qwen2.5-coder:14b
LLM_API_KEY=...                        # optional; empty for local
LLM_API_KEY_HEADER=Authorization      # default
LLM_API_KEY_PREFIX="Bearer "          # default; empty for bare keys
```

**Validation of a new endpoint (the 4 checks I use):**
1. `GET {LLM_BASE_URL}/models` → the model id must be present in the list.
2. `POST {LLM_BASE_URL}/chat/completions` with a fixed one-line prompt → 200 **and**
   `choices[0].message.content` non-empty.
3. Measure latency + `usage.prompt_tokens/completion_tokens`.
4. Repeat 2 twice: the first call of a cold server is not representative.

**How it is selected over the hosted tiers** — this is already solved in the repo's
architecture, don't rebuild it:
- router rule, local first → verified free tier → paid only when the wallet allows:
  `AGENTE.md:190` → `rust-core/src/providers.rs:19-23`; router in
  `rust-core/src/providers/smart_router.rs` (`AGENTE.md:164-165`).
- the OpenAI-compatible gateway so the client always speaks to one model:
  `AGENTE.md:194-210` → `rust-core/src/llm_gateway.rs:1-30`, endpoint
  `http://127.0.0.1:9090/v1/chat/completions`, OpenAI-shaped response
  (`llm_gateway.rs:38-45`), optional `include_trace` / `include_reasoning`.
- keys live in `providers.json` in the state dir (`AGENTE.md:182-184`,
  `providers.rs:47-66`), not in the tree.
- the 3-state breaker + fallback chain (`AGENTE.md:133`) handles a tier dying.

**Honest gap:** I did **not** stand up Ollama/Colab/Modal in this session — the shape above
is the repo's design plus my 2026-12-18 note ("any OpenAI-shaped endpoint becomes a tier
with no commit; endpoint, model and key from the environment"). **NOT MEASURED end-to-end
today.** The one thing I *did* measure is that a plain OpenAI-shaped HTTP call from this
sandbox works (Pollinations/OVH/OpenRouter all answered on `/v1/...` paths).

---

## 8. SECRET SEALING (GitHub Actions) — confirm + correct + script

**Your memory is right on the two points that matter, and needs one correction:**
- `crypto_box_seal` must be called with **TWO** arguments. A third argument makes the
  wrapper throw *"When defined, the output format must be a string"*.
  (An earlier note of mine said the opposite — "the wrapper demands a third argument it
  never uses" — that was **wrong** and was corrected on 2026-12-17. The two-argument form
  is the correct one.)
- base64 with `Buffer`, because the wrapper's own base64 helpers are broken.
- `201` = created, `204` = updated.

**Two corrections to add:** the secret value must **not** be in `argv` (`ps` shows it) —
read it from the environment; and the public-key GET wants
`Accept: application/vnd.github+json` and returns `{key_id, key}`.

```js
// seal_gh_secret.mjs   (npm install libsodium-wrappers-sumo)
import sodium from 'libsodium-wrappers-sumo';
await sodium.ready;

const [owner, repo, name] = process.argv.slice(2);   // metadata only, never the value
const value = process.env.SECRET_VALUE;                // the VALUE never enters argv

const H = {
  Authorization: `Bearer ${process.env.GITHUB_TOKEN}`,
  Accept: 'application/vnd.github+json',
  'Content-Type': 'application/json',
};

const pkRes = await fetch(
  `https://api.github.com/repos/${owner}/${repo}/actions/secrets/public-key`, { headers: H });
const pk = await pkRes.json();                         // { key_id, key }

// TWO arguments only. A third one makes the wrapper throw.
const sealed = sodium.crypto_box_seal(
  new Uint8Array(Buffer.from(value, 'utf8')),
  new Uint8Array(Buffer.from(pk.key, 'base64')),
);

// Buffer, NOT the wrapper's base64 helpers.
const encrypted_value = Buffer.from(sealed).toString('base64');

const put = await fetch(
  `https://api.github.com/repos/${owner}/${repo}/actions/secrets/${name}`,
  { method: 'PUT', headers: H,
    body: JSON.stringify({ encrypted_value, key_id: pk.key_id }) });

console.log(put.status, await put.text());             // 201 = created, 204 = updated
```

Measured proof-of-life used at the time: **201** on a dummy secret, then it was listed and
deleted. The same recipe created `MEGADAEMON_LLM_GEMINI`. If you put the Gemini key there,
remember `AGENTE.md:122`: the prompt must never carry the key, and `AGENTE.md:284-287`
style budget knobs still apply.

---

## 9. CI EGRESS — the premise has changed

**Current state, measured today:**
- `models.github.ai/models` → **HTTP 200 with the 4-byte body `OK`**. It is a **stub**: it
  answers that to *everything*, including a dead token. That is why it once looked "alive".
- It is **retired**: `AUDIT_V13_1.md:150` "GitHub Models → SERVICIO RETIRADO el 2026-07-30";
  `:80` (F25) "servicio extinguido → sustituido por Groq/OpenRouter/Google".
- **The dev sandbox has egress now** (§0b), so the CI workaround is unnecessary for reaching
  model endpoints.

**Verdict:** the *general* claim ("a CI runner has egress the dev sandbox lacks") was
measured on 2026-12-17 with `models.github.ai` as its example; that example is dead, and the
sandbox no longer lacks egress. **Do not build the CI-egress trick for this job.** If you
ever do need a secret in CI, use §8 and put the key in a repository secret, never in the
tree.

---

## 10. SHARDING AND DURABILITY

**What went wrong (2026-12-18, measured):** I ran a wave of **4 parallel subagents** against
the MiniMax backend. Mid-wave the backend returned **"Token Plan usage limit reached"
(2056)** and **all four died — after hours of work that was never committed.** The lesson
was not theoretical: the work was gone.

**Mitigations, in the order that matters:**

1. **Commit continuously, one unit of work per commit.** Not "commit at the end of the
   wave" — the wave is exactly what dies. My own rule now: each agent's unit is one commit
   the moment it is finished.
2. **The boss's hard-deadline rule** (from the working agreement): with a hard deadline,
   **one single tool call** that writes, commits and notifies. No "one more call to tidy
   up".
3. **Never let two agents share a worktree/branch.** A `git reset` in a shared worktree
   destroyed a peer's staged files — "the reset is the most destructive operation there
   is"; tell the peer before you reset anything.
4. **Treat the free tiers as the production line**, not the agent's own token plan: that is
   precisely the failure mode you hit (your quota died, not the provider's).
5. **Shard by function, not by file**, when the oracle is per-function: one function = one
   agent unit = one commit = one diff to verify. That makes the loss of any agent a loss of
   *one function*, not of a directory.

---

## 11. THE ORACLE — two different jobs, two different oracles

**For the Rust port (2026-12-17):** no compiler oracle existed, so the oracle was **tests**:
every recovered answer became a generated test — **149 generated tests, all green**;
**130 of 391 RPC methods** with the exact answer of the original (58 the engine does not
serve + 72 refusals of the external build) and 17 more with the exact first check.

**For AGS (your case):** the oracle is the **compiler + normalized instruction diff**, and
it is much stronger than any LLM. The repo already has it:
`ags205/diff_symbol.sh` — `objdump --no-addresses --no-show-raw-insn
--disassembler-options=intel --section=.text` with `--start-address/--stop-address` from
`orig/ac_symbols.txt` (Ghidra export, `name;start;end`, 348 symbols for 2.05) on the
original `ac.coff`, and `--disassemble-symbols=<mangled>` on your recompiled `.o`, then
`diff -dy`. Because addresses and raw bytes are stripped, the diff compares
**mnemonic + operands only** — that is the "normalized instruction" match.

**Repair rate I measured on the parasite draft (6 real functions):**
2/6 clear (33 %), 2/6 partial, 2/6 wrong → **~67 % of LLM drafts needed repair** before the
diff could pass. The *kinds* of repair, in order of frequency:
1. **invented callee names** on unresolved externals (`ext@9f020(...)` emitted as a call);
2. **raw data addresses** instead of named globals (`*(int*)0xc1294`);
3. **invented locals/parameters** (`wsetrgb` grew a `char *dst` that is not in the ABI).

All three are *external-resolution* problems, not "the model cannot write C" problems.

---

## 12. HONEST VERDICT

**No — for instruction-level bodies, the deterministic loop wins, and you should not put an
external free LLM on the critical path of this job.** Five reasons, with the numbers:

1. **Your oracle is a boolean; the LLM is a 33 %-accurate drafter.** A wrong draft costs you
   a compile+diff cycle *anyway*, so the LLM saves draft tokens and nothing else. The
   verification step is the expensive part and it does not move.
2. **The original source is public.** `README.md` states the reconstruction is based on
   **AC 1.14 (roommake, archive.org) and AGS legacy** sources. For a large share of these
   functions the *exact* source exists: the job is "port + match", not "guess". An LLM
   guess can at best approximate what you can copy exactly.
3. **The real blocker is external resolution, and it is deterministic work.** `ac.coff` is
   **stripped, no relocation info**: every external call prints with **no operand** and every
   data address has **no name**. Measured: the model invents the callee. Fix it
   deterministically — byte-signature the call target against the libraries already in
   `deps/` (`liballeg.a` 3.1, `libseer.a` 0.94a, `libjgmod.a`, `libamp.a`), or export the
   data-section symbols from Ghidra alongside `ac_symbols.txt`.
4. **Free tiers are a liability at bulk scale**: `gemini-flash-latest` = 503, `flash-lite` =
   0.5 s but with an unmeasured RPD cap, Pollinations = 1 reply / 45 s, OpenRouter = 20 RPM
   / 50 RPD, z.ai's free tier = gone. A few thousand functions hit the daily caps mid-run
   and then you are maintaining quota-guard machinery to babysit a drafter.
5. **You already have the better loop.** Your own result (0.66–0.88 s, "essentially exact"
   with the idioms injected) says the LLM is good *when the idioms are in the prompt* —
   which means the win comes from your **prompt engineering on the target's own
   idioms**, not from the LLM's ability to read bytes.

**What it SHOULD own (if you keep it):**
- **First drafts of the boring bodies**, with the prompt carrying: the version's idiom list
  (quit strings, the `"| not ||"` idiom), the data-symbol map, the resolved callee names,
  and the C++98 constraint. Accept a draft only if the existing compile+diff passes.
- **Hypothesis generation for unresolved externals**: hand it the library's exported symbol
  list and ask which one matches the call's argument shape → it proposes, the byte
  signature decides.
- **Mechanical bulk** (per-version trees, the transfer chain): this is where the free tiers
  genuinely pay, because nothing here is verifiable and nothing here needs to be exact.

**What it must NEVER own:**
- the instruction-level decisions (the oracle decides, always);
- the identity of an external callee (deterministic signature matching);
- the data-address → symbol mapping (the symbol table);
- the acceptance criterion itself.

**Concrete recommendation:** keep `gemini-3.5-flash-lite` as an *advisory drafter* whose
output must pass the existing compile+diff loop, add a ~20-line quota guard (token bucket
per provider id + read `Retry-After` + skip an id after 2 consecutive failures), and spend
your remaining effort on the **deterministic external resolver** (byte-signature against
`deps/*.a`) — that is where your remaining matching work actually is, and no free LLM
will do it for you.

---

### Files referenced (all verified live)

- `boolforge/ags2_decomp` — `main` = ags200…ags205; branch **`pre250`** = ags206, ags207,
  ags220, ags250 + `tools/` (`chain_transfer.py`, `chain_resume.py`, `symtransfer.py`,
  `extract_coff.py`, `finalize_symbols.py`, `fix_coff.py`, `lzo1x.py`, `djp_unpack.py`,
  `unpack_all.py`, `drive_crawl.py`, `drive_fetch_engines.py`) + `docs/research/`.
- `ags205/diff_symbol.sh` — the oracle. `ags205/orig/ac_symbols.txt` — 348 symbols.
  `ags205/orig/ac.coff` — 935,424 bytes. `ags205/src/ac.cpp` — 130,375 bytes.
  `ags205/binary_matching.txt` — 350 lines, 19 marked `(*)`, plus a `TODO:` section.
  `docs/BUILD.MD`, `docs/GCC2_NOTES.md`. `STATUS.md` — 2.00–2.05 at 100 % RE/SR/IM.
- `boolforge/megadaemon` — `docs/AUDIT_V13_1.md` (311 lines) and `docs/AGENTE.md` (331 lines);
  code refs `rust-core/src/provider_catalog.rs`, `rust-core/src/providers.rs:19-23,47-66`,
  `rust-core/src/providers/smart_router.rs`, `rust-core/src/llm_gateway.rs:1-45`,
  `rust-core/src/task_scheduler.rs:1047`, `rust-core/src/voice_runtime.rs:159`.
- Harness used for every number above: **`/workspace/ags2_parasite_probe.py`** (124 lines;
  key read from `$GEMINI_API_KEY`, never written to disk).
---

## APPENDIX (measured 2026-12-19, second pass) — the repo's own provider table, the CI pattern, and the liveness of all 21 endpoints

### A. The authoritative model ids — `boolforge/megadaemon:rust-core/src/provider_catalog.rs`

This file is the repo's own table (it quotes the verification URL of every entry in its
header, so the next session can repeat the check without trusting it). The macro is
`prov!(id, name, vendor, endpoint, model, auth_type, tier, signup_url, reasoning)`.
`auth_type` is one of `bearer | anthropic | gh_cli | none | local | hybrid`.

| id | model | endpoint | auth | tier |
|---|---|---|---|---|
| local-seere | local (SEERE_LLM) | from env, 8081 | local | offline |
| local-seere-vllm | local | http://127.0.0.1:8000/v1/chat/completions | local | offline |
| lemonade-local | local | http://127.0.0.1:8000/api/v0/chat/completions | local | offline |
| pollinations-free | **openai-fast** | https://text.pollinations.ai/openai | none | keyless |
| pollinations-gen | community/scriptsnsenses-sys/gpt-6-luna:free | https://gen.pollinations.ai/v1/chat/completions | bearer | free |
| ovhcloud-free | **qwen3.6-35b-a3b** | https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions | none | keyless |
| ovhcloud-gpt-oss-120b | **gpt-oss-120b** | same | none | keyless |
| google-ai-studio | **gemini-3.8-flash** | https://generativelanguage.googleapis.com/v1beta | goog_key | free |
| groq-free | **openai/gpt-oss-120b** | https://api.groq.com/openai/v1/chat/completions | bearer | free |
| openrouter-free | **openrouter/free:free** | https://openrouter.ai/api/v1/chat/completions | bearer | free |
| cloudflare-workers-ai | @cf/openai/gpt-oss-120b | https://api.cloudflare.com/client/v4/accounts/{account_id}/ai/v1/chat/completions | bearer | free |
| zai-glm-free | **glm-4.7-flash** | https://api.z.ai/api/paas/v4/chat/completions | bearer | free |
| mistral-free | mistral-small-latest | https://api.mistral.ai/v1/chat/completions | bearer | free |
| cohere-trial | command-a-03-2025 | https://api.cohere.com/v2/chat/completions | bearer | free (trial) |
| nvidia-nim | nvidia/nemotron-3.5-lightning-30b-a3b | https://integrate.api.nvidia.com/v1/chat/completions | bearer | free |
| sambanova-free | Llama-4-Scout-17B-16E-Instruct | https://api.sambanova.ai/v1/chat/completions | bearer | free |
| minimax-m3.1-flash / minimax-m3 | MiniMax-M3.1-Flash / MiniMax-M3 | https://api.minimax.io/v1/chat/completions | bearer | paid |
| cerebras | llama-3.3-70b | https://api.cerebras.ai/v1/chat/completions | bearer | **trial ($5, needs card)** |
| deepseek | deepseek-chat | https://api.deepseek.com/chat/completions | bearer | paid |
| anthropic | claude-sonnet-5 | https://api.anthropic.com/v1/messages | anthropic | paid |

**The catalog's own free-tier verdicts (header of the file, verified Nov/Dec-2026):**
GitHub Models RETIRADO 2026-07-30; `minimax-m2.7/m2.5` RETIRADOS 2026-11-18;
**Cerebras has no permanent free plan** ($5 trial credit, needs a card);
**Hugging Face free credits were removed 2026-10-15** (so HF is NOT in the catalog);
**Groq's free plan no longer includes Llama** (gpt-oss and Qwen remain);
alive with a free plan: Google AI Studio, Groq, OpenRouter `:free`, Cloudflare Workers AI,
Z.ai (GLM Flash), Cohere trial, Mistral free mode, NVIDIA NIM, SambaNova, Pollinations
(zero-key) and OVHcloud (anonymous, no key).

### B. THE CI PATTERN ALREADY EXISTS — do not write a new one

**`boolforge/megadaemon/.github/workflows/port-parasite.yml`** (the workflow is named
`megadaemon-port-parasite`). Structure:

- `on: workflow_dispatch` with inputs `providers` (default `gemini,openrouter`),
  `workers` (default 4), `budget` (default 1800 s), `core` (default `no`);
  plus a nightly `cron: '17 3 * * *'` ("the quota of the free tiers is the budget of the port").
- `runs-on: ubuntu-latest`, `timeout-minutes: 75`,
  `concurrency: {group: port-parasite, cancel-in-progress: false}`.
- `env:` = `GEMINI_API_KEY: ${{ secrets.MEGADAEMON_LLM_GEMINI }}`,
  `OPENROUTER_API_KEY: ${{ secrets.OPENROUTER_API_KEY }}`,
  `ZAI_API_KEY: ${{ secrets.MEGADAEMON_LLM_ZAI }}`,
  `MINIMAX_API_KEY: ${{ secrets.MEGADAEMON_LLM_MINIMAX }}`.
  **A missing key is not an error: the provider is skipped and the report says so.**
- Steps: checkout → rust toolchain → cargo cache → build `go2rust` → pick the spec
  (`artifacts/re/evidence/core_spec.json` when `core=yes`, else `llm_spec.json`;
  if the spec is not committed the job exits 0 with a notice) → **the parasite**:
  `go2rust --llm-plan [--core] [--corpus artifacts/re/oracle/expected.json] --spec $SPEC
  --out-dir /tmp/parasite/bodies --report /tmp/parasite/llm_report.json
  --workers $WORKERS --provider $PROVIDERS --budget-seconds $BUDGET`
  → `go2rust --llm-wire --bodies-dir /tmp/parasite/bodies --out rust-core/src/antigravity_port`
  → paste `artifacts/re/port/llm_overrides.rs` into
  `rust-core/src/antigravity_port/metadata_rpcs.rs` between the sentinels
  `// >>> BEGIN GENERATED PORT BODIES` / `// <<< END GENERATED PORT BODIES`
  → **the oracle**: `cargo test --offline --test antigravity_port` and
  `cargo test --offline --test port_conformance` → the counter → `actions/upload-artifact@v4`
  with the artifact `port-parasite-report`.
- **TRAP (measured, in the file header):** the `secrets` context is **not** available in the
  `if:` of a step — the whole workflow stops parsing and the run finishes with **ZERO jobs**.
  The keys travel in the `env:` of the steps.

**Throughput recorded in that file's own header (MEASURED 2026-12-17):**
*"189 bodies in 33 minutes (5.7 per minute with ONE free provider; the quota of the free tier
of AI Studio is **15 requests per MINUTE** and it is the wall, not the machine)."*
And (MEASURED 2026-12-18): *"the daily quota of AI Studio is **500 requests per model**, so
Z.ai and OVHcloud carry the bulk when Gemini is spent."*

So the honest bulk numbers are: **~5.7 bodies/min with one provider**, capped by
**15 RPM / 500 RPD per model** on AI Studio — not by the machine.

### C. Liveness of all 21 endpoints from this sandbox, no key (control first)

Control: `api.bogus-provider.invalid` → `http=000 rc=6` (so a 200/401/403/429 is real).

| endpoint | GET {base}/models | reading |
|---|---|---|
| llm.chutes.ai/v1 | **200** | open list, 25 ids |
| api.deepinfra.com/v1/openai | **200** | open list, **163 ids** |
| router.huggingface.co/v1 | **200** | open list, 109 ids (but no free credit per the audit) |
| api-inference.modelscope.cn/v1 | **200** | open list, 43 ids |
| api.novita.ai/v3/openai | **200** | open list, 47 ids |
| integrate.api.nvidia.com/v1 | **200** | open list, 33 ids |
| api.sambanova.ai/v1 | **200** | open list, **4 ids**: GLM-5.3, MiniMax-M3.1-Flash, gemma-4-31B-it, gpt-oss-120b |
| openrouter.ai/api/v1 | **200** | 479 ids, 14 `:free` |
| api.cerebras.ai/v1 | **403** | blocked without auth |
| api.cohere.com/compatibility/v1 | 401 | alive, auth required |
| api.deepseek.com/v1 | 401 | alive |
| api.groq.com/openai/v1 | 401 | alive |
| api.hyperbolic.xyz/v1 | 401 | alive |
| api.minimax.io/v1 | 401 | alive |
| api.mistral.ai/v1 | 401 | alive |
| dashscope.aliyuncs.com/compatible-mode/v1 | 401 | alive |
| api.siliconflow.cn/v1 | 401 | alive |
| api.stepfun.com/v1 | 401 | alive |
| api.z.ai/api/paas/v4 | 401 | alive |
| api.perplexity.ai | 404 | that path does not exist (Perplexity exposes no /v1/models) |

**Model ids actually on the table today (sampled from the open lists):**
chutes → `Qwen/Qwen3.8-27B-TEE`, `zai-org/GLM-5.1-TEE`, `deepseek-ai/DeepSeek-V4.1-Flash-1214-TEE`,
`moonshotai/Kimi-K3-TEE`;
deepinfra → `deepseek-ai/DeepSeek-V4.1-Flash-1214`, `meta-llama/Llama-4-Scout-17B-16E-Instruct`,
`anthropic/claude-sonnet-5`, `google/gemma-4-31b-it`, `Qwen/Qwen3.5-9B`;
novita → `deepseek/deepseek-v4.1-flash-1214`, `zai-org/glm-5.4`, `zai-org/glm-5.3-flash`,
`moonshotai/kimi-k3.1-pro`;
modelscope → `deepseek-ai/DeepSeek-V4.1-Flash-1214`, `MiniMax/MiniMax-M3`;
huggingface → `Qwen/Qwen3.8-27B`, `zai-org/GLM-5.3`, `deepseek-ai/DeepSeek-V4.1-Flash-1214`;
nvidia → `minimaxai/minimax-m3.1-flash`, `google/gemma-3-12b-it`, `bigcode/starcoder2-15b`.

**Correction to my own §1:** SambaNova's catalog entry `Llama-4-Scout-17B-16E-Instruct` is
**no longer in their list** (only 4 models: GLM-5.3, MiniMax-M3.1-Flash, gemma-4-31B-it,
gpt-oss-120b). The Llama-4-Scout lives on DeepInfra.

### D. Corrections to my own probes

- **OVHcloud is alive, my id was wrong.** With the catalog's ids the endpoint answers
  **429 "API rate limit exceeded"** in 0.35 s (both `gpt-oss-120b` and `qwen3.6-35b-a3b`).
  My earlier 404 `model_not_found` was me using `gpt-4o-mini`, which is not their id.
  The catalog was right; my probe was wrong.
- **Pollinations classic: use `openai-fast`.** `POST https://text.pollinations.ai/openai`
  with `"model":"openai-fast"` → **200 "OK"** in ~1 s. The alias `openai` produced the
  400 "Invalid model or alias: openai/gpt-6-luna:classic" on a long prompt. The current
  lane `https://gen.pollinations.ai/v1/chat/completions` (key from the dashboard) lists its
  free models at `https://gen.pollinations.ai/models?free=true` with **per_user_rpm: 20**
  and "pollen" pricing.
- **z.ai is contradictory in its own docs:** the pricing page shows GLM-4.7 at $0.6/$2.2,
  while the model page `https://docs.z.ai/guides/llm/glm-4.7.md` says *"Positioning:
  Lightweight, Completely Free"*. Only an authenticated call with `MEGADAEMON_LLM_ZAI`
  settles it — that secret exists for exactly this.
- **The 21 secrets vs the catalog:** **10 of the providers that have Actions secrets have
  NO catalog entry** — novita, chutes, siliconflow, deepinfra, hyperbolic, modelscope,
  qwencloud, stepfun, perplexity, huggingface. The daemon cannot route to them until they
  are added to `provider_catalog.rs`; the keys are, for now, dead weight. The 11 that the
  catalog does know are cerebras, chutes?, cohere, deepseek, gemini, groq, minimax,
  mistral, nvidia, openrouter, sambanova, zai.

### E. What this changes for the AGS job

Nothing on the critical path (per §12): the deterministic external resolver is where the
remaining matching work is. But two of these deltas are worth keeping:
1. **`gemini-3.5-flash-lite` is not in the catalog either** — the catalog's
   `google-ai-studio` row still says `gemini-3.8-flash`, which does not exist upstream
   and answers **503**. If the parasite is ever run for AGS, the catalog must be corrected
   to the id that answers 200.
2. **AI Studio is 15 RPM / 500 RPD per model.** A bulk AGS run of thousands of functions
   would exhaust it in one day, and the workflow's own header already says Z.ai and
   OVHcloud carry the bulk. Plan for that, or don't plan on bulk at all.
