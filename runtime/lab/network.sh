#!/bin/sh
export PATH=/bin:/sbin:/usr/bin:/usr/sbin
umask 077
mkdir -p /run /tmp /run/wpa_supplicant
state() { printf '%s\n' "$1" > /tmp/wifi.state.tmp; mv /tmp/wifi.state.tmp /tmp/wifi.state; }
if [ ! -e /sys/class/net/wlan0 ]; then state 'DRIVER INDISPONIVEL'; exit 1; fi
case "$1" in
 scan)
  state 'BUSCANDO REDES'
  ifconfig wlan0 up || { state 'FALHA AO LIGAR WIFI'; exit 1; }
  if ! /usr/sbin/iw dev wlan0 scan > /tmp/wifi.scan.raw 2>/tmp/wifi.scan.error; then state 'FALHA NA BUSCA'; exit 1; fi
  awk '
   function emit(){if(length(name)>0){gsub(/\t/," ",name);print secure "\t" name}}
   /^BSS /{emit();name="";secure=0}
   /RSN:|WPA:/{secure=1}
   /SSID: /{name=substr($0,index($0,"SSID: ")+6)}
   END{emit()}
  ' /tmp/wifi.scan.raw > /tmp/wifi.networks.tmp
  mv /tmp/wifi.networks.tmp /tmp/wifi.networks
  count=$(wc -l < /tmp/wifi.networks)
  if [ "$count" -eq 0 ]; then state 'NENHUMA REDE ENCONTRADA'; else state 'ESCOLHA UMA REDE'; fi
  ;;
 connect)
  state 'CONECTANDO'
  [ -f /tmp/.wifi-request ] || { state 'DADOS AUSENTES'; exit 1; }
  { IFS= read -r ssid; IFS= read -r password; IFS= read -r secured; } < /tmp/.wifi-request
  psk=$(/lab/wifi-psk < /tmp/.wifi-request)
  rm -f /tmp/.wifi-request
  ssid_hex=$(printf '%s' "$ssid" | od -An -tx1 | tr -d ' \n')
  conf=/tmp/wifi-session.conf
  [ -d /persist/documents ] && conf=/persist/wifi.conf
  if [ "$secured" = 1 ]; then
   password=''
   [ "${#psk}" -eq 64 ] || { state 'SENHA INVALIDA'; exit 1; }
   printf 'ctrl_interface=/run/wpa_supplicant\nupdate_config=0\nnetwork={\nssid=%s\npsk=%s\n}\n' "$ssid_hex" "$psk" > "$conf"
   psk=''
  else
   printf 'ctrl_interface=/run/wpa_supplicant\nupdate_config=0\nnetwork={\nssid=%s\nkey_mgmt=NONE\n}\n' "$ssid_hex" > "$conf"
  fi
  chmod 600 "$conf"
  exec /bin/sh /lab/wifi-connect.sh "$conf"
  ;;
 disconnect)
  /sbin/wpa_cli -p /run/wpa_supplicant -i wlan0 disconnect >/dev/null 2>&1
  ifconfig wlan0 down
  state 'DESCONECTADO'
  ;;
 *) exit 2;;
esac
