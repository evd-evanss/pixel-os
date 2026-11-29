#!/bin/sh
export PATH=/bin:/sbin:/usr/bin:/usr/sbin
exec > /tmp/services.log 2>&1
/lab/driver-loader cnss2.ko
/lab/set-value /sys/kernel/cnss/fs_ready 1
# A calibracao a frio e assincrona; a carga prematura e rejeitada.
for attempt in $(seq 1 30); do
 /lab/driver-loader qca_cld3_wlan.ko && break
 sleep 2
done

/bin/sh /lab/wifi-monitor.sh > /tmp/wifi-monitor.log 2>&1 &

for attempt in $(seq 1 30); do
 [ -e /sys/class/net/wlan0 ] && break
 sleep 1
done
if [ -f /persist/wifi.conf ]; then
 /bin/sh /lab/wifi-connect.sh /persist/wifi.conf > /tmp/wifi-autoconnect.log 2>&1
fi
