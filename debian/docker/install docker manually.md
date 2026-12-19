# 0. Install from official packages

 You need to download a new file each time you want to upgrade Docker Engine.

#### Go to https://download.docker.com/linux/debian/dists/

    Select your Debian version in the list.

    Go to pool/stable/ and select the applicable architecture (amd64, armhf, arm64, or s390x).

    Download the following deb files for the Docker Engine, CLI, containerd, and Docker Compose packages:
        containerd.io_<version>_<arch>.deb
        docker-ce_<version>_<arch>.deb
        docker-ce-cli_<version>_<arch>.deb
        docker-buildx-plugin_<version>_<arch>.deb
        docker-compose-plugin_<version>_<arch>.deb

####    Install the .deb packages. 
```bash
    sudo apt install ./docker* ./containerd.io*
```

####  check status && version in bash:
 ```bash
     docker --version
     sudo systemctl status docker
 ```   

# 1. Save your sys storage by shifting dirs to ~/docker

#### > /var/lib/containerd, /var/lib/docker are system storage blackhole 

###  Stop everything that writes to the stores
```bash
    sudo systemctl stop docker.socket docker.service containerd
    sudo systemctl is-active docker containerd   # both should print inactive


# Stopping docker.socket matters — otherwise the next docker ps silently restarts the daemon mid-copy .
```
###  Copy data with metadata preserved

#### Use separate directories for Docker and containerd — don't nest one inside the other .
 ```bash   
    NEW_DOCKER=/home/$USER/docker/docker-data
    NEW_CONTAINERD=/home/$USER/docker/containerd-data

    sudo mkdir -p "$NEW_DOCKER" "$NEW_CONTAINERD"
    sudo rsync -aHAX --numeric-ids --info=progress2 /var/lib/docker/      "$NEW_DOCKER/"
    sudo rsync -aHAX --numeric-ids --info=progress2 /var/lib/containerd/  "$NEW_CONTAINERD/"

    sudo chmod 711 "$NEW_DOCKER" "$NEW_CONTAINERD"
    sudo du -sh /var/lib/docker "$NEW_DOCKER"
    sudo du -sh /var/lib/containerd "$NEW_CONTAINERD"


# -aHAX keeps owners, hard links, ACLs and xattrs — plain cp -r will corrupt overlay state later .
```
###  Point Docker at the new data-root

#### Verify /etc/docker/daemon.json is empty (new user) 
```bash
    cat /etc/docker/daemon.json

# don't overwrite other keys if it's not empty, add {"data-root": "/home/<RealName>/docker/docker-data"}
```
#### merge into empty JSON, :
    
    sudo tee /etc/docker/daemon.json >/dev/null <<EOF
    {
    "data-root": "/home/$USER/docker/docker-data"
    }
    EOF

#### Validate before restarting:
```bash    
    sudo dockerd --validate --config-file /etc/docker/daemon.json
```
#### > /etc/docker/daemon.json belongs to you, config settings, Docker reads it only :
| Key  |  cause if lost |
| :---: | :---:| 
| `registry-mirrors`  |  `pulls slow down or start timing out `|
|`insecure-registries`|`private registry pulls fail with TLS errors`|
|`log-opts `          |`container logs grow unbounded again → disk fills weeks later`|
|`exec-opts:native.cgroupdriver=systemd`| `kubelet on the same node stops working`|
|`default-address-pools / bip `| `new subnets collide with your LAN/VPN`|
|`features: containerd-snapshotter`| `Docker boots on a different store → images "vanish"`|





# 1.3 Point containerd at the new root

#### goto : /etc/containerd/config.toml,Uncomment #root = "/var/lib/containerd" (remove the leading #) and set it to your path:
 ```bash      
    root = "/home/YOURUSER/docker/containerd-data"
 
# set root as a top-level key, i.e. before the first [section] header, or it gets swallowed into whatever section precedes it :
 ```
#### If the file doesn't exist yet(very unusual):
```bash   
    sudo containerd config default | sudo tee /etc/containerd/config.toml
    # then edit the root = line
    sudo grep -nE '^(root|state) =' /etc/containerd/config.toml

#Under AppArmor (Debian/Ubuntu) there's usually nothing extra to do for a plain /home path.
```
# 1.6 Park the old dirs, then start

#### Renaming (not deleting) gives you a rollback and proves nothing is still reading the old path :
```bash
    sudo mv /var/lib/docker      /var/lib/docker.old
    sudo mv /var/lib/containerd  /var/lib/containerd.old

    sudo systemctl daemon-reload
    sudo systemctl start containerd
    sudo systemctl start docker
```

# 2. Grant Socket Permission(new user)

1. **Add usr to the docker group and ensure Docker is running:** 5 sec.

Add `usr` to the `docker` group and make sure the `docker` service is active:
```bash
sudo usermod -aG docker "$USER"
sudo systemctl enable --now docker
```
*Verification:* `sudo systemctl is-active docker` outputs `active`, and `getent group docker` includes `userName`.

2. **Activate the docker group in your current shell:** 10 sec.

Run `newgrp docker` to open a subshell with the `docker` group active (or log out and back in for all new terminals):

```bash
newgrp docker
```
*Verification:* Running `id -nG` in the current shell lists `docker`.
# 1.9 Verify — don't trust "it started"
```bash
    docker info --format '{{.DockerRootDir}} {{.Driver}}'
    sudo containerd config dump | grep -E '^root'
    docker images
    docker ps -a
    docker volume ls


#All your images/containers/volumes should be listed. Run one container (docker run --rm hello-world) to confirm the snapshotter can actually write to the new location.
```
*Removing Old Dirs*:Only after a few days of `clean operation`:
```bash
sudo rm -rf /var/lib/docker.old /var/lib/containerd.old
```


⚠️ Two gotchas that bite people:

- Don't set `containerd root` to the same directory as `Docker data-root` — two daemons fighting over one store corrupts it .

- If /home is on `NFS/sshfs`, stop. Containerd needs a local `fs (ext4/xfs)` — overlay snapshots + hard links don't survive `network filesystems` .

