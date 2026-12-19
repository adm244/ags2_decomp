# DRAFTING LANES — measured 2026-12-19 with the REAL keys

Load the pool first (never prints a value):
    source /workspace/tools/pool_env.sh

USABLE (http 200, real key, real latency):
  groq      openai/gpt-oss-120b                     200  0.17 s   <- fastest
  nvidia    nvidia/nemotron-3.5-lightning-30b-a3b   200  0.22 s
  cohere    command-a-03-2025                      200  0.26 s   <- endpoint /v2/chat
  gemini    gemini-3.5-flash-lite                   200  0.38 s
  minimax   MiniMax-M3.1-Flash                      200  0.48 s   (PAID tier)

DO NOT SEND WORK TO: openrouter (429 free-models-per-day, needs 10 credits),
chutes/deepinfra/deepseek/huggingface/mistral/sambanova/novita (402/403 balance),
cerebras (the id changed), perplexity (id dead), hyperbolic (Cloudflare 1010),
zai (429 transient, retry later), modelscope/qwencloud/siliconflow/stepfun (401).

With a 4 s pace per body the LANES are the bottleneck, not the model: four lanes
is roughly four times the draft rate of the single gemini lane.
