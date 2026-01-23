distrobox create --root --image debian:bookworm-backports --init --unshare-all --home /home/deck/Mestrado/ContainerHomes/SistemasEmbebidosIoT --name SistemasEmbebidosIoT-Docker --additional-packages "systemd" --additional-flags "--network=host"

distrobox enter --root SistemasEmbebidosIoT-Docker

# Follow https://docs.docker.com/engine/install/debian/ install instructions