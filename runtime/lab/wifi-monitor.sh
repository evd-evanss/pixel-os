#!/bin/sh
export PATH=/bin:/sbin:/usr/bin:/usr/sbin
while :; do
 status=$(/sbin/wpa_cli -p /run/wpa_supplicant -i wlan0 status 2>/dev/null)
 state=$(printf '%s\n' "$status" | sed -n 's/^wpa_state=//p')
 address=$(printf '%s\n' "$status" | sed -n 's/^ip_address=//p')
 case "$state" in
 COMPLETED) case "$address" in ''|0.0.0.0) link=2;; *) link=3;; esac;;
 SCANNING|ASSOCIATING|ASSOCIATED|4WAY_HANDSHAKE|GROUP_HANDSHAKE) link=1;;
 *) link=0;; esac
 printf '%s\n' "$link" > /tmp/wifi.link.tmp
 mv /tmp/wifi.link.tmp /tmp/wifi.link
 sleep 2
done
