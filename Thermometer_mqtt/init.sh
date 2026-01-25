#!/bin/bash
set -e

# node-red setup
mkdir -p .ct_deps/node-red

#influxdb2 setup
mkdir -p .ct_deps/influxdb2/data
mkdir -p .ct_deps/influxdb2/config
mkdir -p .ct_deps/influxdb2/env
echo "admin" > ".ct_deps/influxdb2/env/influxdb2-admin-username"

read -s -p "InfluxDb2 admin password:" influxdb2_admin_password
echo "$influxdb2_admin_password" > ".ct_deps/influxdb2/env/influxdb2-admin-password"
unset $influxdb2_admin_password

# mosquitto setup
mkdir -p .ct_deps/mosquitto/config
mkdir -p .ct_deps/mosquitto/data
mkdir -p .ct_deps/mosquitto/log
cp ./mosquitto.conf .ct_deps/mosquitto/config/mosquitto.conf
touch .ct_deps/mosquitto/config/passwd

docker compose up -d
echo "Waiting for services to go" && sleep 5
echo "Set mosquitto admin password:"
touch .ct_deps/mosquitto/config/passwd
docker exec -it mosquitto chmod 700 /mosquitto/config/passwd
docker exec -it mosquitto mosquitto_passwd -c /mosquitto/config/passwd admin
sed -i 's/^allow_anonymous[[:space:]]\+true/allow_anonymous false/' .ct_deps/mosquitto/config/mosquitto.conf
docker compose restart mosquitto