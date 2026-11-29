#!/bin/sh
export PATH=/bin:/sbin:/usr/bin:/usr/sbin
[ "$interface" = wlan0 ] || exit 1
case "$1" in
 deconfig) ifconfig wlan0 0.0.0.0 ;;
 bound|renew)
  case "$ip:$subnet" in *[!0-9.:]*) exit 1;; esac
  ifconfig wlan0 "$ip" netmask "$subnet" up || exit 1
  route del default dev wlan0 2>/dev/null
  for gateway in $router; do case "$gateway" in *[!0-9.]*) continue;; esac; route add default gw "$gateway" dev wlan0; break; done
  : > /etc/resolv.conf
  for server in $dns; do case "$server" in *[!0-9.]*) continue;; esac; printf 'nameserver %s\n' "$server" >> /etc/resolv.conf; done
  ;;
esac
exit 0
