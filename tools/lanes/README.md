# tools/lanes — externalized compute lanes

Run `bash provision.sh` (auto-picks the best credential in /workspace/secrets_in, else falls back
to GitHub Actions and never fails). See UNLOCK_LANES.md at the repo root for the click-by-click.

| file | what it does |
|---|---|
| provision.sh | drop-box detection, lane selection, fallback |
| worker_startup.sh | boot script of a VM/machine (clone pre250 -> worker_run.sh) |
| worker_run.sh | the CPU work: sweep_worker.py + resolve_externals.py + draft_shard.py, then push worker/<lane> |
| sweep_worker.py / judge_local.py | judge.py logic vendored for a worker without DOSBox |
| fetch_objects.py | download the DJGPP objects artifact (engine-objs-ags206) or a zip |
| gcp_provision.py / gcp_auth.py / gcp_vertex_check.py | GCP e2-micro + keyless Vertex verification |
| gcp_device_code.sh | device-code consent attempt (measured REJECTED, exits 3) |
| oci_provision.py | Oracle Always Free launch (REST + HTTP signature) |
| fly_provision.py | Fly machine launch (REST) |
| actions_dispatch.py | GitHub Actions dispatch (the fallback) |
| measure_probe.py / measurements.json | the live measurements behind UNLOCK_LANES.md |
