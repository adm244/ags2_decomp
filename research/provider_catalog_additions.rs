// PROVIDER_CATALOG_ADDITIONS.rs — ready to paste into
//   boolforge/megadaemon : rust-core/src/provider_catalog.rs
//
// MEASURED 2026-12-19. Every endpoint below answered a live call from the dev
// sandbox; the control probe was api.bogus-provider.invalid -> rc=6.
// Model ids marked [MEASURED] were read from the provider's OWN open model list
// (no key needed). Ids marked [UNVERIFIED] need one authenticated call:
// use verify_provider_keys.sh inside a runner of megadaemon.
//
// WHY THE TEN NEW ENTRIES START AS "trial" AND NOT "free":
//   the repo's tier_free() only accepts "free" | "keyless" | "offline" and the
//   router sends the free tier first. Claiming "free" without evidence would
//   route the parasite into a paid endpoint. Promote a row only when the script
//   prints a 200 with a free allowance.

// ---------------- TWO FIXES TO THE EXISTING ROWS ----------------
// MEASURED: gemini-3.8-flash does NOT exist upstream; it answers 503 "high
// demand". The id that answers 200 is gemini-3.5-flash-lite (0.47-0.67 s/call).
prov!( "google-ai-studio", "Google AI Studio (Gemini 3.5 Flash Lite, free tier without a card)",
       "Google", "https://generativelanguage.googleapis.com/v1beta", "gemini-3.5-flash-lite",
       "goog_key", "free", "https://aistudio.google.com/apikey", false ),

// MEASURED: SambaNova's live list has only 4 models:
//   GLM-5.3, MiniMax-M3.1-Flash, gemma-4-31B-it, gpt-oss-120b.
//   "Llama-4-Scout-17B-16E-Instruct" is no longer offered (it lives on DeepInfra).
prov!( "sambanova-free", "SambaNova Cloud (GLM-5.3 / MiniMax-M3.1-Flash / gpt-oss-120b)",
       "SambaNova", "https://api.sambanova.ai/v1/chat/completions", "gpt-oss-120b",
       "bearer", "free", "https://cloud.sambanova.ai/", false ),

// THE TEN PROVIDERS THAT HAVE A SEALED KEY BUT NO CATALOG ENTRY:
//   novita, chutes, siliconflow, deepinfra, hyperbolic, modelscope, qwencloud,
//   stepfun, perplexity, huggingface
//
// LIVENESS MEASURED (GET {base}/models, no key):
//   chutes 200 | deepinfra 200 | modelscope 200 | novita 200 | huggingface 200
//   siliconflow 401 | hyperbolic 401 | qwencloud 401 | stepfun 401 | perplexity 404
//   (401 = alive, key required. 404 = that path does not exist: Perplexity
//    exposes no /v1/models.)
//
// FREE-TIER VERDICT (provider's own docs, fetched 2026-12-19):
//   novita       -> NOT FREE for agent calls: "usage-based", trial credits only,
//                   "LLM calls made by an agent are billed separately"
//   huggingface  -> NOT FREE for free users: monthly credits = None; PRO = $2/mo
//   chutes, deepinfra, qwencloud, modelscope, siliconflow, stepfun, hyperbolic,
//   perplexity   -> NOT VERIFIED (pricing pages rendered client-side or the
//                   fetch failed). Do NOT label them "free" until proven.

// [MEASURED id] chutes — 25 models open, no key: Qwen/Qwen3.8-27B-TEE,
//   zai-org/GLM-5.1-TEE, deepseek-ai/DeepSeek-V4.1-Flash-1214-TEE, moonshotai/Kimi-K3-TEE
prov!( "chutes-free", "Chutes AI (open model list, 25 ids)",
       "Chutes", "https://llm.chutes.ai/v1/chat/completions", "Qwen/Qwen3.8-27B-TEE",
       "bearer", "trial", "https://chutes.ai/", false ),

// [MEASURED id] deepinfra — 163 models open, no key:
//   deepseek-ai/DeepSeek-V4.1-Flash-1214, meta-llama/Llama-4-Scout-17B-16E-Instruct,
//   anthropic/claude-sonnet-5, google/gemma-4-31b-it, Qwen/Qwen3.5-9B
prov!( "deepinfra-free", "DeepInfra (open model list, 163 ids)",
       "DeepInfra", "https://api.deepinfra.com/v1/openai/chat/completions",
       "deepseek-ai/DeepSeek-V4.1-Flash-1214",
       "bearer", "trial", "https://deepinfra.com/", false ),

// [MEASURED id] novita — 47 models open, no key: zai-org/glm-5.4,
//   zai-org/glm-5.3-flash, deepseek/deepseek-v4.1-flash-1214, moonshotai/kimi-k3.1-pro
// NOTE: the docs say agent LLM calls are BILLED. Keep "trial" until proven otherwise.
prov!( "novita-trial", "Novita AI (trial credits; agent calls are billed)",
       "Novita", "https://api.novita.ai/v3/openai/chat/completions", "zai-org/glm-5.3-flash",
       "bearer", "trial", "https://novita.ai/", false ),

// [MEASURED id] modelscope — 43 models open, no key:
//   deepseek-ai/DeepSeek-V4.1-Flash-1214, MiniMax/MiniMax-M3, deepseek-ai/DeepSeek-V4-Flash-0731
prov!( "modelscope-free", "ModelScope (open model list, 43 ids)",
       "ModelScope", "https://api-inference.modelscope.cn/v1/chat/completions",
       "deepseek-ai/DeepSeek-V4.1-Flash-1214",
       "bearer", "trial", "https://modelscope.cn/", false ),

// [MEASURED id] huggingface — 109 models open, no key: Qwen/Qwen3.8-27B, zai-org/GLM-5.3,
//   deepseek-ai/DeepSeek-V4.1-Flash-1214
// NOTE: free users have NO monthly credits -> not free.
prov!( "huggingface-router", "Hugging Face Router (109 ids; free users have no credits)",
       "HuggingFace", "https://router.huggingface.co/v1/chat/completions", "Qwen/Qwen3.8-27B",
       "bearer", "trial", "https://huggingface.co/", false ),

// [UNVERIFIED id] siliconflow — endpoint alive (401).
prov!( "siliconflow-free", "SiliconFlow (id to confirm with the key)",
       "SiliconFlow", "https://api.siliconflow.cn/v1/chat/completions", "Qwen/Qwen2.5-Coder-32B-Instruct",
       "bearer", "trial", "https://siliconflow.cn/", false ),

// [UNVERIFIED id] hyperbolic — endpoint alive (401).
prov!( "hyperbolic-free", "Hyperbolic (id to confirm with the key)",
       "Hyperbolic", "https://api.hyperbolic.xyz/v1/chat/completions", "meta-llama/Llama-3.3-70B-Instruct",
       "bearer", "trial", "https://hyperbolic.xyz/", false ),

// [UNVERIFIED id] qwencloud — endpoint alive (401).
prov!( "qwencloud-free", "QwenCloud / DashScope compatible-mode (id to confirm with the key)",
       "QwenCloud", "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions",
       "qwen3-coder-plus",
       "bearer", "trial", "https://bailian.console.aliyun.com/", false ),

// [UNVERIFIED id] stepfun — endpoint alive (401).
prov!( "stepfun-free", "StepFun (id to confirm with the key)",
       "StepFun", "https://api.stepfun.com/v1/chat/completions", "step-3.5-flash",
       "bearer", "trial", "https://platform.stepfun.com/", false ),

// [UNVERIFIED id] perplexity — /v1/models does not exist (404); use the base URL directly.
prov!( "perplexity-free", "Perplexity (usage tiers; id to confirm with the key)",
       "Perplexity", "https://api.perplexity.ai/chat/completions", "sonar",
       "bearer", "trial", "https://www.perplexity.ai/settings/api", false ),

// ─────────────────────────────────────────────────────────────────────────────
// THE SECOND HALF OF THE FIX — WITHOUT THIS, THE ROWS ABOVE ARE INERT.
//
// REPLACE the whole const CLAVES_DE_ENTORNO with the block below.
//
// aplicar_claves_de_entorno() fills a missing api_key from the ENVIRONMENT, but
// only for the ids listed here. The vault WINS; the env fills the gap; the key is
// injected IN MEMORY and is never written to the vault, the state file or a log.
// The first non-empty variable of the list wins.
//
// The names are the PLAIN ones (GEMINI_API_KEY, GROQ_API_KEY, …) because that is
// what the CI injects: the workflow maps secret -> env in the env: of the step,
// exactly as port-parasite.yml does
//     GEMINI_API_KEY: ${{ secrets.MEGADAEMON_LLM_GEMINI }}
// The SEALED name is listed too, because the ags-parasite job of that workflow
// exports the secrets under their sealed names; whichever the process env
// carries, the provider finds its key.
//
// The first eleven entries are the ones already in the repo (unchanged).
// ─────────────────────────────────────────────────────────────────────────────

pub const CLAVES_DE_ENTORNO: &[(&str, &[&str])] = &[
    ( "google-ai-studio", &["GEMINI_API_KEY", "GOOGLE_API_KEY", "GOOGLE_GENAI_API_KEY"], ),
    ("groq-free", &["GROQ_API_KEY"]),
    ("openrouter-free", &["OPENROUTER_API_KEY"]),
    ("cerebras", &["CEREBRAS_API_KEY"]),
    ("mistral-free", &["MISTRAL_API_KEY"]),
    ("nvidia-nim", &["NVIDIA_API_KEY"]),
    ("zai-glm-free", &["ZAI_API_KEY"]),
    ("cohere-trial", &["COHERE_API_KEY", "CO_API_KEY"]),
    ("sambanova-free", &["SAMBANOVA_API_KEY"]),
    ("pollinations-gen", &["POLLINATIONS_API_KEY"]),
    ( "cloudflare-workers-ai", &["CLOUDFLARE_API_KEY", "CLOUDFLARE_API_TOKEN"], ),
    // ---- the ten new providers (the ones that had a key and no row) ----
    ( "chutes-free", &["CHUTES_API_KEY", "MEGADAEMON_LLM_CHUTES"], ),
    ( "deepinfra-free", &["DEEPINFRA_API_KEY", "MEGADAEMON_LLM_DEEPINFRA"], ),
    ( "novita-trial", &["NOVITA_API_KEY", "MEGADAEMON_LLM_NOVITA"], ),
    ( "modelscope-free", &["MODELSCOPE_API_KEY", "MEGADAEMON_LLM_MODELSCOPE"], ),
    ( "huggingface-router", &["HUGGINGFACE_API_KEY", "MEGADAEMON_LLM_HUGGINGFACE"], ),
    ( "siliconflow-free", &["SILICONFLOW_API_KEY", "MEGADAEMON_LLM_SILICONFLOW"], ),
    ( "hyperbolic-free", &["HYPERBOLIC_API_KEY", "MEGADAEMON_LLM_HYPERBOLIC"], ),
    ( "qwencloud-free", &["QWENCLOUD_API_KEY", "MEGADAEMON_LLM_QWENCLOUD"], ),
    ( "stepfun-free", &["STEPFUN_API_KEY", "MEGADAEMON_LLM_STEPFUN"], ),
    ( "perplexity-free", &["PERPLEXITY_API_KEY", "MEGADAEMON_LLM_PERPLEXITY"], ),
    // ---- OPTIONAL: paid tiers that the CI already exports but that the repo
    //      never mapped to the environment. Add them only if you want the daemon
    //      to reach MiniMax/DeepSeek without typing the key in the UI. They are
    //      NOT free tiers: the router must not prefer them.
    // ( "minimax-m3.1-flash", &["MINIMAX_API_KEY", "MEGADAEMON_LLM_MINIMAX"], ),
    // ( "deepseek", &["DEEPSEEK_API_KEY", "MEGADAEMON_LLM_DEEPSEEK"], ),
];

// The auth header of the daemon, MEASURED in providers.rs (the match on
// req.auth_type): "anthropic" -> x-api-key + anthropic-version;
// "goog_key" -> x-goog-api-key (Google's native API refuses Authorization: Bearer);
// "none" | "local" -> no auth header; EVERYTHING ELSE ("bearer") ->
// Authorization: Bearer <key>. Always: Content-Type: application/json,
// HTTP-Referer: https://github.com/boolforge/megadaemon,
// X-Title: MegaDaemon Zenith v16.
