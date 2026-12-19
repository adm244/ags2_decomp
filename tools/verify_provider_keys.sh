#!/usr/bin/env bash
# verify_provider_keys.sh - run INSIDE a runner of boolforge/megadaemon, where the
# sealed Actions secrets are readable. Prints, per provider: is the key alive, is
# the model id real, how fast, and what the endpoint says about the free tier.
#
# The key NEVER appears in argv (ps would show it): it goes into a 0600 curl config
# file that is deleted on exit.
#
# Usage (as a step of a workflow):
#   env:
#     MEGADAEMON_LLM_CHUTES: ${{ secrets.MEGADAEMON_LLM_CHUTES }}
#     ... one per provider ...
#   run: bash tools/verify_provider_keys.sh
set -u
TMP=$(mktemp -d); chmod 700 "$TMP"
trap 'rm -rf "$TMP"' EXIT

probe() {                      # probe <name> <base> <model> <KEYVAR> [header-prefix]
  local name="$1" base="$2" model="$3" keyvar="$4"
  local key="${!keyvar:-}"
  local hdr="${5:-Authorization: Bearer}"
  if [ -z "$key" ]; then printf '%-14s NO KEY (%s)\n' "$name" "$keyvar"; return; fi
  local cfg="$TMP/$name.cfg"
  { printf 'url = "%s/models"\n' "$base"
    printf 'header = "%s %s"\n' "$hdr" "$key"
    printf 'header = "Content-Type: application/json"\n'; } > "$cfg"
  chmod 600 "$cfg"
  local models_body models_code
  models_body=$(curl -s -K "$cfg" --max-time 20 -w '\n%{http_code}' "$base/models")
  models_code=$(printf '%s' "$models_body" | tail -n1)
  models_body=$(printf '%s' "$models_body" | sed '$d')
  local has_model="NO"
  printf '%s' "$models_body" | grep -q -- "$model" && has_model="yes"
  local chat_body chat_code t
  { printf 'url = "%s/chat/completions"\n' "$base"
    printf 'header = "%s %s"\n' "$hdr" "$key"
    printf 'header = "Content-Type: application/json"\n'; } > "$cfg"
  chat_body=$(curl -s -K "$cfg" --max-time 45 \
      -d "{\"model\":\"$model\",\"messages\":[{\"role\":\"user\",\"content\":\"Reply with exactly: OK\"}],\"max_tokens\":5}" \
      -w '\n%{http_code} %{time_total}')
  chat_code=$(printf '%s' "$chat_body" | tail -n1 | awk '{print $1}')
  t=$(printf '%s' "$chat_body" | tail -n1 | awk '{print $2}')
  printf '%-14s models=%s model_present=%s chat=%s t=%ss  %s\n' \
     "$name" "$models_code" "$has_model" "$chat_code" "$t" \
     "$(printf '%s' "$chat_body" | head -c 110 | tr '\n' ' ')"
}

echo "=== provider key verification (no key is ever printed) ==="
probe chutes       https://llm.chutes.ai/v1                       "Qwen/Qwen3.8-27B-TEE"               MEGADAEMON_LLM_CHUTES
probe deepinfra    https://api.deepinfra.com/v1/openai            "deepseek-ai/DeepSeek-V4.1-Flash-1214" MEGADAEMON_LLM_DEEPINFRA
probe novita       https://api.novita.ai/v3/openai                 "zai-org/glm-5.3-flash"               MEGADAEMON_LLM_NOVITA
probe modelscope   https://api-inference.modelscope.cn/v1          "deepseek-ai/DeepSeek-V4.1-Flash-1214" MEGADAEMON_LLM_MODELSCOPE
probe huggingface  https://router.huggingface.co/v1                "Qwen/Qwen3.8-27B"                    MEGADAEMON_LLM_HUGGINGFACE
probe siliconflow  https://api.siliconflow.cn/v1                   "Qwen/Qwen2.5-Coder-32B-Instruct"     MEGADAEMON_LLM_SILICONFLOW
probe hyperbolic   https://api.hyperbolic.xyz/v1                   "meta-llama/Llama-3.3-70B-Instruct"   MEGADAEMON_LLM_HYPERBOLIC
probe qwencloud    https://dashscope.aliyuncs.com/compatible-mode/v1 "qwen3-coder-plus"                MEGADAEMON_LLM_QWENCLOUD
probe stepfun      https://api.stepfun.com/v1                      "step-3.5-flash"                      MEGADAEMON_LLM_STEPFUN
probe perplexity   https://api.perplexity.ai                       "sonar"                               MEGADAEMON_LLM_PERPLEXITY
probe gemini       https://generativelanguage.googleapis.com/v1beta/models "gemini-3.5-flash-lite"        MEGADAEMON_LLM_GEMINI "x-goog-api-key:"
probe openrouter   https://openrouter.ai/api/v1                    "z-ai/glm-5.3:free"                   OPENROUTER_API_KEY
probe zai          https://api.z.ai/api/paas/v4                    "glm-4.7-flash"                       MEGADAEMON_LLM_ZAI
probe groq         https://api.groq.com/openai/v1                  "openai/gpt-oss-120b"                 MEGADAEMON_LLM_GROQ
probe cerebras     https://api.cerebras.ai/v1                     "llama-3.3-70b"                       MEGADAEMON_LLM_CEREBRAS
probe sambanova    https://api.sambanova.ai/v1                    "gpt-oss-120b"                        MEGADAEMON_LLM_SAMBANOVA
probe nvidia       https://integrate.api.nvidia.com/v1            "nvidia/nemotron-3.5-lightning-30b-a3b" MEGADAEMON_LLM_NVIDIA
probe mistral      https://api.mistral.ai/v1                      "mistral-small-latest"                MEGADAEMON_LLM_MISTRAL
probe cohere       https://api.cohere.com/v2                      "command-a-03-2025"                   MEGADAEMON_LLM_COHERE

echo
echo "=== reading the verdict ==="
echo "200 = the tier works as written.  402 = no balance / quota spent."
echo "429 = rate limited (note the RPM from the provider docs)."
echo "401 = the key is rejected.  404 = the model id does not exist."
echo "Promote a row to tier free in provider_catalog.rs only after a 200."
