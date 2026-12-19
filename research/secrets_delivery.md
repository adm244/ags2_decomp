# The delivery of the credentials (sealed, never in the tree)

The credentials of boolforge/megadaemon live as GitHub Actions secrets. They
can only be READ inside a runner, so the delivery is a workflow that runs
there and pushes the result to the Drive of the owner.

WHERE IT LIVES (not in this repository, to avoid two sources of truth):

  boolforge/megadaemon @ b0eca75
    .github/workflows/dump-secrets.yml   the delivery (seals + Drive + artifact)
    tools/seal_secrets.mjs              the sealer (runs inside the runner)
    tools/unseal_secrets.mjs            the opener (runs on the machine of the owner)
    tools/boss_public_key.txt            the PUBLIC key of the box

THE TWO COMMANDS
  1) in GitHub: Actions -> dump-secrets -> Run workflow.
     The artefact 'sealed-secrets' (file sealed-secrets.b64) is the ciphertext.
     The Drive file API_KEYS.txt is updated IN PLACE with the plaintext (the
     previous version is kept as API_KEYS.txt.bak-<stamp> in the private root).
  2) on the machine of the owner:
        npm install libsodium-wrappers-sumo
        node tools/unseal_secrets.mjs tools/boss_public_key.txt <PRIVATE_KEY> sealed-secrets.b64 keys.json
        chmod 600 keys.json

THE FOUR TRAPS (all measured, none is a guess)

  1. crypto_box_seal takes TWO arguments (plaintext, publicKey) and
     crypto_box_seal_open takes THREE (ciphertext, publicKey, privateKey).
     A third argument on seal is the OUTPUT FORMAT, not a key: passing a key
     there throws. A two-argument seal_open throws 'privateKey cannot be null
     or undefined'.
  2. The 'secrets' context is NOT available in the 'if:' of a step: the whole
     workflow stops parsing and the run finishes with ZERO jobs. The keys
     travel in the 'env:' of the job.
  3. NAMES='A' 'B' 'C' is NOT an assignment: bash reads it as 'run the
     command B with NAMES=A in its environment', so NAMES stays unset and
     'set -u' kills the step with 'NAMES: unbound variable' (exit 127).
     'bash -n' does NOT catch this. The list is ONE string.
  4. A value with newlines (MEGADAEMON_GOOGLE_ADC is a multi-line JSON)
     breaks a naive KEY=VALUE parser. It is emitted as NAME__b64=<base64>
     and a single-line value keeps NAME=VALUE.

THE ORDER OF THE STEPS (b0eca75)

  The file API_KEYS.txt is LOCKED (its 'anyone with the link' permission is
  removed) BEFORE the new plaintext is written into it, so the plaintext
  never coexists with a public permission. A PATCH of the content does NOT
  re-create the permission.

WHAT WAS EXECUTED (2026-12-19, in a sandbox with libsodium-wrappers-sumo 0.8.4)

  - the YAML parses: 8 steps, 25 env keys, 2 inputs;
  - bash -n of every run body: 0 errors;
  - the sealer step EXECUTED with fake values (one single-line, one
    multi-line JSON, one empty): 3 sealed, the notice said '3 credentials of
    the 24', the log printed names and lengths only;
  - the round trip seal -> unseal -> identical (the multi-line value is
    byte-exact);
  - both artefacts are mode 600;
  - a wrong private key does NOT open the box (exit 1, nothing written).

THE 24 SECRETS OF THE REPOSITORY

  21 MEGADAEMON_LLM_* (CEREBRAS, CHUTES, COHERE, DEEPINFRA, DEEPSEEK, GEMINI,
  GROQ, HUGGINGFACE, HYPERBOLIC, MINIMAX, MISTRAL, MODELSCOPE, NOVITA, NVIDIA,
  OPENROUTER, PERPLEXITY, QWENCLOUD, SAMBANOVA, SILICONFLOW, STEPFUN, ZAI)
  + OPENROUTER_API_KEY + MEGADAEMON_GDRIVE_CREDENTIAL + MEGADAEMON_GOOGLE_ADC
  = 24. ANTHROPIC_API_KEY and the three MIRROR_* do NOT exist; a reference to
  a secret that does not exist resolves to the empty string and is skipped.

THE KEY

  The box is addressed to the public key of the repository. Its private half
  is NOT in the repository (never). Keep it in a 0600 file, off the tree, off
  the logs and off the argv.