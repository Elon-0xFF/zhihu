
```markdown
# Ruby on gfx906 (MI50) — Docker quick start

Build the gfx906 image, run it with the Qwen4 GGUF mounted, talk to it from the
harness, then shut it down cleanly.

> **Naming note.** The project docs assume `docker build -t ruby .`. Here the image is
> tagged `ruby:gfx906`, so **everywhere the docs say `ruby`, use `ruby:gfx906`**.
> The container is named `ruby` (a container name, not the image).
```
---

## 0. Edit the Dockerfile

```bash
cd ~/mi50/ruby-gfx906
mv ./Dockerfile ./Dockerfilebak
```

Find and **remove** the buildkit syntax line:

```dockerfile
# syntax=docker/dockerfile:1
```

Find the first `FROM` line and **change it to**:

```dockerfile
FROM mixa3607/rocm-gfx906:10.1-complete AS toolchain
```

Verify before building:

```bash
head -20 Dockerfile | grep -nE 'syntax|^FROM'
```

You want the `FROM mixa3607/...` line and **no** `# syntax=` line.

---

## 1. Build

```bash
cd ~/mi50/ruby-gfx906
docker build --pull=false --progress=plain \
  --build-arg BUILD_JOBS=$(nproc) \
  -t ruby:gfx906 .
```

`--pull=false` keeps the base layer off the network; `--progress=plain` prints every
step so a failure is readable.

---

## 2. Confirm the build produced an image

```bash
docker images ruby:gfx906
docker history ruby:gfx906 | head -5
```

A few GB means the build is done.

---

## 3. Run the server

### 3.1 Check the GPU group GIDs first

```bash
getent group video render
```

If `render` does not exist, drop the `--group-add "$(getent group render ...)"` flag
below — `video` alone is enough on most setups.

### 3.2 Start the container

```bash
docker run --rm -it --name ruby \
  --device=/dev/kfd --device=/dev/dri \
  --group-add video \
  --group-add "$(getent group render | cut -d: -f3)" \
  --security-opt seccomp=unconfined \
  -p 8080:8080 \
  -v /home/mrbean/models/Qwen4-35B-A3B-GGUF:/models \
  -e MODEL=Qwen4-35B-A3B-UD-Q4_K_M-00001-of-00002.gguf \
  -e KV=q8_0 \
  -e CTX=131000 \
  -e MMPROJ=mmproj-F16.gguf \
  -e MTP=2 \
  -e G9_SPLIT=1,0:22 \
  ruby:gfx906
```

### 3.3 What the environment variables do

| Variable   | Value                     | Meaning |
|------------|---------------------------|---------|
| `MODEL`    | `...-00001-of-00002.gguf` | Model file inside `/models`. This is a **split** GGUF: both shards (`00001` *and* `00002`) must be in the mounted directory. |
| `KV`       | `q8_0`                    | 8-bit KV cache — roughly halves KV VRAM versus `f16`. |
| `CTX`      | `131000`                  | Requested context. If it does not fit, the server logs `fit: --ctx ... does not fit` and uses the largest that does. |
| `MMPROJ`   | `mmproj-F16.gguf`         | Multimodal projector, needed for images/video. |
| `MTP`      | `2`                       | MTP (multi-token prediction) draft depth. `0` disables it. |
| `G9_SPLIT` | `1,0:22`                  | Two-card **layer split**: layers `[0,22)` on card `1` (far), the rest plus the head on card `0` (home). Drop the `:22` to let the server pick the K that fits the most context. |

### 3.4 Connect (second shell)

```bash
docker exec -it ruby ruby-harness
```

---

## 4. Clean shutdown

1. In the harness: **Ctrl+D**.
2. In the server shell: **Ctrl+C**, or from the second shell:

```bash
docker stop -t 30 ruby
```

`-t 30` gives the server 30 s to flush checkpoints and release the GPUs before SIGKILL.

Because the container was started with `--rm`, Docker **removes it automatically** on
exit — the `docker rm ruby` / `docker rm -f ruby` lines are unnecessary (and the first
one errors with "No such container"). Only force if `stop` hangs:

```bash
docker ps -a --filter name=ruby    # should be empty
```

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| `permission denied` on `/dev/kfd` or `/dev/dri` | Re-run with both `--device` flags and the `video` / `render` group adds (3.1). |
| `G9_SPLIT=...: want far,home or far,home:K with two of the N visible cards` | Both cards must be visible inside the container; check that `--device=/dev/dri` exposes all of them. |
| `K must be <lo> .. <hi>` | Choose a K in the reported range, or omit `:K`. |
| `--ctx 131000 does not fit` | Lower `CTX`, keep `KV=q8_0`, or set `MTP=0`. |
| Model file not found | Wrong mount path or `MODEL` name; check `ls /home/mrbean/models/Qwen4-35B-A3B-GGUF`. |
| Port 8080 in use | Change the host side, e.g. `-p 8081:8080`. |
``