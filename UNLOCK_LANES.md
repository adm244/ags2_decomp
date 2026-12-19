# UNLOCK LANES — what the owner clicks, and what happens by itself

_Measured 2026-12-19. Every verdict below is an HTTP/JSON answer from the real endpoint (this sandbox accepts every TCP connection, so a TCP probe means nothing; control probes: HTTPS to oauth2.googleapis.com:9443 → TLS EOF, bogus host → DNS error, while 443 answers 404/200 from Google). Evidence: `tools/lanes/measurements.json` (no secret in it)._

## The one command that picks the best lane you have unlocked

```bash
bash /workspace/tools/lanes/provision.sh            # auto: gcp -> oci -> fly -> actions (falls back, never fails)
bash /workspace/tools/lanes/provision.sh --dry-run  # only show what is detected
```

It reads the drop box **`/workspace/secrets_in/`** (mode 700; files forced to 600). Drop ONE file there, run the command, done. Nothing else to type.

---

## Where things stand today (measured)

| lane | state | evidence |
|---|---|---|
| **GitHub Actions** (fallback, always works) | **WORKS — MEASURED end to end** | `GITHUB_TOKEN` = user `boolforge`, admin+push on `boolforge/ags2_decomp` and `megadaemon` (HTTP 200, `permissions.push=true`); Actions enabled (`enabled: true`, `allowed_actions: all`); `provision.sh --lane actions` → dispatch HTTP **204** → run [50488194362](https://github.com/boolforge/ags2_decomp/actions/runs/50488194362) **completed success** → pushed branch `worker/ci` with `work/lanes/ci/SUMMARY.md` (measured; drafts/sweep skipped because the repo has 0 secrets and no objects artifact) |
| **GCP** (service-account key) | blocked on you: no key file exists | no `gcp_service_account.json` in `secrets_in`; the pooled Google credential is **Drive-scope only** (below) |
| **Oracle Cloud** (API key) | blocked on you: no account / API key | no `oci_config` / `oci_key.pem`; no `oci` CLI here (the provisioner is REST-only) |
| **Fly.io** (token) | blocked on you; **not free any more** | no `fly_token`; Fly's own pricing page: the smallest always-on machine is **$2.19 / 30 days** |
| Google **device-code consent** | **REJECTED by Google** | `POST oauth2.googleapis.com/device/code` → **HTTP 401** `invalid_client`: "Invalid client type."; token exchange → **HTTP 401** `invalid_client`: "This client is not allowed to use the device flow." (`tools/lanes/gcp_device_code.sh` reproduces it and exits 3) |
| Pooled Google credential scopes | **Drive only** — Compute / Colab / Vertex unreachable | token refresh HTTP 200, `scope: https://www.googleapis.com/auth/drive`; Cloud Resource Manager **403**, Service Usage **403**, Generative Language **403**, API Keys **403**, Cloud Run **403** (all "insufficient authentication scopes"); Drive files **200** |

---

## Lane 1 — GitHub Actions (no click; works this minute)

**URL:** https://github.com/boolforge/ags2_decomp/actions  (HTTP 200)

1. Open the URL. Optional: **worker-lane → Run workflow → lane `ci` → Run workflow**.
2. Or skip even that: `bash /workspace/tools/lanes/provision.sh --lane actions` dispatches it and prints `RUN_URL=…`.

**What happens automatically:** `tools/lanes/worker_run.sh` in the fork: sweep (only if the DJGPP objects are supplied as the artifact `engine-objs-ags206`, else skipped with a note) → `resolve_externals.py` → drafting with `work/parasite/draft_shard.py` on the usable lanes, only when the lane keys exist as **this repo's** Actions secrets (measured: `boolforge/ags2_decomp` has **0** secrets; `megadaemon` has 24) → results committed under `work/lanes/ci/` and pushed to branch **`worker/ci`** (never force). The DOSBox + DJGPP compile stays in the existing DOSBox pool.

_If you want Actions to draft too:_ repo → **Settings → Secrets and variables → Actions → New repository secret**; names `MEGADAEMON_LLM_GROQ`, `MEGADAEMON_LLM_COHERE`, `MEGADAEMON_LLM_GEMINI` (values are in the Drive file `API_KEYS.txt`). Without them the sweep still runs and drafting prints SKIP.

---

## Lane 2 — Google Cloud: a service-account key (best value: a free VM + Vertex Gemini)

**Why not the device-code flow?** Google rejects it for the only client in the pool (401 `invalid_client`, see the table). The manual path below is the one that works.

**URL (open in a browser):** https://console.cloud.google.com/iam-admin/serviceaccounts  (HTTP 200)

1. Sign in, pick or create a project (top bar → project picker → **New project**, e.g. `ags2-worker`).
2. Left menu **APIs & Services → Enable APIs and Services** → search **Compute Engine API** → **Enable**; then **Vertex AI API** → **Enable**.
3. **IAM & Admin → Service accounts → Create service account**, name `ags2-worker` → **Create and continue**.
4. **Add roles** (three): **Compute Instance Admin (v1)**, **Service Usage Admin**, **Vertex AI User** → **Continue → Done**.
5. Open the new service account → tab **Keys → Add key → Create new key → JSON → Create**. A `.json` file downloads.
6. Put it in the drop box with **this exact name**, then run:

```bash
mv ~/Downloads/*.json /workspace/secrets_in/gcp_service_account.json
chmod 600 /workspace/secrets_in/gcp_service_account.json
bash /workspace/tools/lanes/provision.sh
```

**What happens automatically:** `provision.sh` sees the file → mints an access token from the key (RS256 JWT) → enables `compute.googleapis.com`, `serviceusage.googleapis.com`, `aiplatform.googleapis.com` → creates an **e2-micro** VM with the startup script in the first free-tier zone that accepts it (`us-central1-a`, `us-west1-b`, `us-east1-b`; 30 GB standard disk) → waits for RUNNING and prints the IP → confirms SSH with `gcloud compute ssh` (or prints the exact command if the Cloud SDK is absent) → runs the **keyless Vertex Gemini check** (`gcp_vertex_check.py`: OAuth token from the key, no API key; lists publisher models, calls `generateContent`, prints the HTTP status — 200 = the keyless lane works). The VM boots `tools/lanes/worker_startup.sh` → clones `boolforge/ags2_decomp` `pre250` → `worker_run.sh` → pushes results to `worker/gcp`. Lane keys reach the VM as the instance metadata attribute `worker-env` (never in argv or logs; chmod 600 on the VM).

**Free tier:** one e2-micro per month in us-west1 / us-central1 / us-east1 (Google Cloud Free Program). A billing account is required to enable the APIs; the e2-micro stays at $0 if it is the only e2-micro and uses the 30 GB disk.

---

## Lane 3 — Oracle Cloud Always Free (biggest free VM: 4 OCPU / 24 GB Ampere, or Micro)

**URL:** https://cloud.oracle.com/  — sign-up: https://signup.oraclecloud.com  (HTTP 200 on the console)

1. Create an **Always Free** account; pick a **home region** (it cannot be changed later); open **Compute → Instances** once.
2. Top-right avatar → **My profile → API keys → Add API key → Generate API key pair → Download private key**.
3. A box titled **View Configuration** appears → click **Copy**. Paste it into `/workspace/secrets_in/oci_config`; save the downloaded key as `/workspace/secrets_in/oci_key.pem` (chmod 600 both). The config must contain `user`, `fingerprint`, `tenancy`, `region` lines.
4. Optional: put your SSH public key in `/workspace/secrets_in/oci_ssh_key.pub`.
5. Run `bash /workspace/tools/lanes/provision.sh` (or `--lane oci`).

**What happens automatically:** `oci_provision.py` (REST, HTTP-signature with the key) finds the first availability domain and a public subnet (creating VCN + internet gateway + route + SSH-22 security list if none), picks the latest Ubuntu platform image, launches **VM.Standard.E2.1.Micro**, falls back to **VM.Standard.A1.Flex (1 OCPU / 6 GB)** if the Micro quota is taken, waits for RUNNING, prints the public IP and SSH command; cloud-init runs the same `worker_startup.sh` → pushes to `worker/oci`.

**UNMEASURED:** no Oracle credential existed here, so this lane's code has not been run against Oracle's API. If it fails, `provision.sh` falls back to Actions automatically.

---

## Lane 4 — Fly.io (paid; only if you want it)

**URL:** https://fly.io/user/personal_access_tokens  (HTTP 200)

1. Sign in → **Create token** → name `ags2-worker` → **Create token** → copy the value.
2. Save it as one line in `/workspace/secrets_in/fly_token` (chmod 600).
3. `bash /workspace/tools/lanes/provision.sh --lane fly`.

**What happens automatically:** `fly_provision.py` creates app `ags2-worker-<rand>` and a 1-CPU / 512 MB Debian machine that pulls `worker_startup.sh` from the repo and runs it → pushes to `worker/fly`. **Cost:** $2.19 / 30 days for the smallest always-on machine (Fly pricing page).

---

## The device-code attempt, in one paragraph

`tools/lanes/gcp_device_code.sh` implements the full Google OAuth device-code flow (prints the verification URL + code and polls). With the only Google client in the pool it is refused before any code is issued: **401 `invalid_client` — "Invalid client type."**, and the token endpoint confirms **401 `invalid_client` — "This client is not allowed to use the device flow."** So there is no URL to open for it; the alternative is Lane 2 (service-account JSON key).

## The scope fact you must know

The pooled Google credential refreshes fine (HTTP 200) but the token response's `scope` is only `https://www.googleapis.com/auth/drive`. Measured with that token: Cloud Resource Manager **403**, Service Usage **403**, Generative Language **403**, API Keys **403**, Cloud Run **403** — "Request had insufficient authentication scopes" — while Drive **200**. The device flow would not change that (it is the client that fails); a **new service-account key** (Lane 2) replaces it for Compute / Vertex.

## Order of value

1. https://github.com/boolforge/ags2_decomp/actions — already works, no click needed.
2. https://console.cloud.google.com/iam-admin/serviceaccounts — one key = a free VM + Vertex Gemini (ends the scope block).
3. https://cloud.oracle.com/ — Always Free Ampere/Micro VM (biggest free CPU; needs an account).
4. https://fly.io/user/personal_access_tokens — small machine, costs ~$2.19/month.
