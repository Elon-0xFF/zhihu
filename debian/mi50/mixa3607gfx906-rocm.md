## 0. Check the host first

```bash
ls -l /dev/kfd /dev/dri
lsmod | grep amdgpu
id
```

You need `/dev/kfd` and at least one `/dev/dri/renderD*` to exist, `amdgpu` loaded, and your user in the `video` and `render` groups. If not:

```bash
sudo usermod -aG video,render $USER
# then log out and back in
```

Host-side ROCm kernel driver (`amdgpu-dkms`) must be installed — the container only brings user-space ROCm .

## 1. Pull Docker Image
```bash
docker pull docker.io/mixa3607/rocm-gfx906:10.1-complete
```
#### `Wait`   for extracting after `download complete`

## 2. Run the image with GPU passthrough
####   Get the host `numeric GIDs`:  
```bash
docker run -it --rm \
  --device=/dev/kfd \
  --device=/dev/dri \
  --group-add "$(getent group video  | cut -d: -f3)" \
  --group-add "$(getent group render | cut -d: -f3)" \
  --security-opt seccomp=unconfined \
  docker.io/mixa3607/rocm-gfx906:10.1-complete \
  bash
```

Then inside the container:

```bash
rocminfo | grep -iE 'gfx|Name'
```

`rocm-smi` should now list your Radeon VII / MI50 (gfx906). `rocminfo` confirms the agent is enumerated as `gfx906` .

## 4. Troubleshooting `rocm-smi` still empty

- **`ls: /dev/kfd: No such file`** → Docker Desktop on Linux is unsupported for ROCm; use host-installed Docker (`docker.io` package) .
- **`lsmod | grep amdgpu` empty** → `sudo modprobe amdgpu`, check `dmesg | grep amdgpu`. Secure Boot must be off if using `amdgpu-dkms` .
- **Permission denied** → you're missing `video`/`render` groups, or you haven't re-logged in after `usermod` .
- **`rocminfo` shows the card but `rocm-smi` errors** → try `rocminfo | grep gfx` first; if it reports `gfx906` natively, **do not set `HSA_OVERRIDE_GFX_VERSION`** — on gfx906/KFD it's already correct and an inherited override can break `hipInit`.
- **Card shows but compute fails later** → for gfx906 the usual env is `HSA_ENABLE_SDMA=0`, `HSA_USE_SVM=0`, `GPU_MAX_HW_QUEUES=1`, `PYTORCH_ROCM_ARCH=gfx906`.

> Note: gfx906 (Radeon VII / MI50 / Radeon Pro VII) is **deprecated** in upstream ROCm , which is exactly why this patched `mixa3607` image exists — it carries the user-space bits upstream dropped . Host kernel driver still has to be real `amdgpu-dkms`.

**Would you like a reusable `docker-compose.yml` for this gfx906 container?**

