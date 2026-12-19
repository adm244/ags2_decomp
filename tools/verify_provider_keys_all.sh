#!/usr/bin/env bash
# verify_provider_keys_all.sh - MEASURE every credential of the common pool
# against its own endpoint, with the REAL keys.
#
# It answers the one question the parasite needs: which of the 21 credentials
# of boolforge/megadaemon are genuinely usable today, and which model id
# answers. The key NEVER appears in argv (ps would show it): it goes into a
# 0600 curl config file that is deleted on exit.
#
#   bash tools/verify_provider_keys_all.sh            # markdown table
#   bash tools/verify_provider_keys_all.sh --csv
#
# The pool is read from /workspace/.pool/credentials.json (ws_credentials.sh)
# or from the environment (MEGADAEMON_LLM_* / OPENROUTER_API_KEY).
set -u
POOL_JSON="${WS_POOL_JSON:-/workspace/.pool/credentials.json}"
TMP=$(mktemp -d); chmod 700 "$TMP"
trap 'rm -rf "$TMP"' EXIT

getkey() {  # getkey <NAME> -> prints the value or nothing
  local n="$1"
  if [ -f "$POOL_JSON" ]; then
    python3 -c "import json,sys;d=json.load(open('$POOL_JSON'));print(d.get('$n',''),end='')"
  else
    printenv "$n" 2>/dev/null || true
  fi
}

probe() {  # probe <name> <base> <model> <KEYVAR> [hdr] [hdrval]
  local name="$1" base="$2" model="$3" keyvar="$4" hdr="${5:-Authorization: Bearer}" hdrval="${6:-}"
  local key
  key=$(getkey "$keyvar")
  if [ -z "$key" ]; then printf '| %-13s | %-34s | NO KEY | - | - | %s |\n' "$name" "$model" "$keyvar"; return; fi
  local cfg="$TMP/$name.cfg"
  { printf 'url = "%s/chat/completions"\n' "$base"
    printf 'header = "%s %s"\n' "$hdr" "$key"
    printf 'header = "Content-Type: application/json"\n'; } > "$cfg"
  chmod 600 "$cfg"
  local out code t body
  out=$(curl -s -K "$cfg" --max-time 45 \
    -d "{\"model\":\"$model\",\"messages\":[{\"role\":\"user\",\"content\":\"Reply with exactly: OK\"}],\"max_tokens\":8}" \
    -w '\n%{http_code} %{time_total}' 2>/dev/null)
  code=$(printf '%s' "$out" | tail -n1 | awk '{print $1}')
  t=$(printf '%s' "$out" | tail -n1 | awk '{print $2}')
  body=$(printf '%s' "$out" | head -c 150 | tr '\n' ' ')
  local verdict
  case "$code" in
    200) verdict='USABLE' ;;
    402) verdict='no balance / quota spent' ;;
    429) verdict='rate limited (see the RPM)' ;;
    401|403) verdict='the key is rejected' ;;
    404) verdict='the model id does not exist' ;;
    *) verdict="see the body" ;;
  esac
  printf '| %-13s | %-34s | %-4s | %-6s | %-28s | %s |\n' "$name" "$model" "$code" "${t:-?}s" "$verdict" "$(printf '%s' "$body" | head -c 60)"
}

probe_gemini() {  # the endpoint of Gemini is NOT /chat/completions
  local name="$1" model="$2" keyvar="$3" key
  key=$(getkey "$keyvar")
  if [ -z "$key" ]; then printf '| %-13s | %-34s | NO KEY | - | - | %s |\n' "$name" "$model" "$keyvar"; return; fi
  local cfg="$TMP/gemini.cfg" out code t body
  { printf 'url = "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent"\n' "$model"
    printf 'header = "x-goog-api-key: %s"\n' "$key"
    printf 'header = "Content-Type: application/json"\n'; } > "$cfg"
  chmod 600 "$cfg"
  out=$(curl -s -K "$cfg" --max-time 45 \
    -d '{"contents":[{"parts":[{"text":"Reply with exactly: OK"}]}],"generationConfig":{"maxOutputTokens":16}}' \
    -w '\n%{http_code} %{time_total}' 2>/dev/null)
  code=$(printf '%s' "$out" | tail -n1 | awk '{print $1}')
  t=$(printf '%s' "$out" | tail -n1 | awk '{print $2}')
  body=$(printf '%s' "$out" | head -c 150 | tr '\n' ' ')
  local verdict
  case "$code" in
    200) verdict='USABLE' ;; 429) verdict='rate limited / quota out' ;;
    400|401|403) verdict='the key is rejected' ;;
    404) verdict='the model id does not exist' ;;
    *) verdict='see the body' ;;
  esac
  printf '| %-13s | %-34s | %-4s | %-6s | %-28s | %s |\n' "$name" "$model" "$code" "${t:-?}s" "$verdict" "$(printf '%s' "$body" | head -c 60)"
}

echo '| provider      | model                            | http | time  | verdict                     | body |'
echo '|---------------|----------------------------------|------|-------|------------------------------|------|'
probe_gemini    gemini         gemini-3.5-flash-lite            MEGADAEMON_LLM_GEMINI
probe_gemini    gemini-2nd     gemini-flash-lite-latest         MEGADAEMON_LLM_GEMINI
probe          openrouter     https://openrouter.ai/api/v1       z-ai/glm-5.3:free                 OPENROUTER_API_KEY
probe          openrouter-alt https://openrouter.ai/api/v1       meta-llama/llama-3.3-70b-instruct:free OPENROUTER_API_KEY
probe          openrouter-repo https://openrouter.ai/api/v1      z-ai/glm-5.3:free                 MEGADAEMON_LLM_OPENROUTER
probe          groq           https://api.groq.com/openai/v1    openai/gpt-oss-120b               MEGADAEMON_LLM_GROQ
probe          cerebras       https://api.cerebras.ai/v1        llama-3.3-70b                     MEGADAEMON_LLM_CEREBRAS
probe          chutes         https://llm.chutes.ai/v1          Qwen/Qwen3.8-27B-TEE              MEGADAEMON_LLM_CHUTES
probe          cohere         https://api.cohere.com/v2         command-a-03-2025                 MEGADAEMON_LLM_COHERE
probe          deepinfra      https://api.deepinfra.com/v1/openai deepseek-ai/DeepSeek-V4.1-Flash-1214 MEGADAEMON_LLM_DEEPINFRA
probe          deepseek       https://api.deepseek.com          deepseek-chat                     MEGADAEMON_LLM_DEEPSEEK
probe          huggingface    https://router.huggingface.co/v1  Qwen/Qwen3.8-27B                  MEGADAEMON_LLM_HUGGINGFACE
probe          hyperbolic     https://api.hyperbolic.xyz/v1     meta-llama/Llama-3.3-70B-Instruct MEGADAEMON_LLM_HYPERBOLIC
probe          minimax        https://api.minimax.io/v1         MiniMax-M3.1-Flash                MEGADAEMON_LLM_MINIMAX
probe          mistral        https://api.mistral.ai/v1         mistral-small-latest              MEGADAEMON_LLM_MISTRAL
probe          modelscope     https://api-inference.modelscope.cn/v1 deepseek-ai/DeepSeek-V4.1-Flash-1214 MEGADAEMON_LLM_MODELSCOPE
probe          novita         https://api.novita.ai/v3/openai   zai-org/glm-5.3-flash             MEGADAEMON_LLM_NOVITA
probe          nvidia         https://integrate.api.nvidia.com/v1 nvidia/nemotron-3.5-lightning-30b-a3b MEGADAEMON_LLM_NVIDIA
probe          perplexity     https://api.perplexity.ai         sonar                             MEGADAEMON_LLM_PERPLEXITY
probe          qwencloud      https://dashscope.aliyuncs.com/compatible-mode/v1 qwen3-coder-plus  MEGADAEMON_LLM_QWENCLOUD
probe          sambanova      https://api.sambanova.ai/v1        gpt-oss-120b                      MEGADAEMON_LLM_SAMBANOVA
probe          siliconflow    https://api.siliconflow.cn/v1     Qwen/Qwen2.5-Coder-32B-Instruct   MEGADAEMON_LLM_SILICONFLOW
probe          stepfun        https://api.stepfun.com/v1       step-3.5-flash                    MEGADAEMON_LLM_STEPFUN
probe          zai            https://api.z.ai/api/paas/v4      glm-4.7-flash                     MEGADAEMON_LLM_ZAI
