#!/bin/sh
export PATH=/bin:/sbin:/usr/bin:/usr/sbin
umask 077
mkdir -p /run /run/wpa_supplicant /tmp
state() { printf '%s\n' "$1" > /tmp/wifi.state.tmp; mv /tmp/wifi.state.tmp /tmp/wifi.state; }
conf=$1
[ -c /dev/urandom ] || { state 'ERRO DO SISTEMA: SEM ALEATORIEDADE'; exit 1; }
[ -f "$conf" ] || { state 'CONFIGURACAO AUSENTE'; exit 1; }
ifconfig wlan0 up || { state 'FALHA AO LIGAR WIFI'; exit 1; }
if [ -s /run/wpa_supplicant.pid ]; then
 pid=$(cat /run/wpa_supplicant.pid)
 case "$pid" in *[!0-9]*|'') ;; *) [ "$(cat "/proc/$pid/comm" 2>/dev/null)" = wpa_supplicant ] && kill "$pid";; esac
 sleep 1
fi
# Sem -d ou -K: nunca registrar chaves.
: > /tmp/wifi-auth.log
state 'INICIANDO AUTENTICACAO'
/sbin/wpa_supplicant -D nl80211 -i wlan0 -c "$conf" > /tmp/wifi-auth.log 2>&1 &
printf '%s\n' "$!" > /run/wpa_supplicant.pid
ready=0
for n in $(seq 1 5); do
 if /sbin/wpa_cli -p /run/wpa_supplicant -i wlan0 ping 2>/dev/null | grep -q '^PONG'; then ready=1; break; fi
 sleep 1
done
[ "$ready" = 1 ] || { state 'SERVICO WIFI NAO INICIOU'; exit 1; }
state 'AUTENTICANDO NA REDE'
ok=0
for n in $(seq 1 35); do
 if /sbin/wpa_cli -p /run/wpa_supplicant -i wlan0 status 2>/dev/null | grep -q '^wpa_state=COMPLETED'; then ok=1; break; fi
 if grep -q 'WRONG_KEY' /tmp/wifi-auth.log; then state 'SENHA RECUSADA PELA REDE'; exit 1; fi
 sleep 1
done
[ "$ok" = 1 ] || { state 'REDE NAO CONCLUIU AUTENTICACAO'; exit 1; }
state 'OBTENDO ENDERECO IP'
/bin/busybox udhcpc -i wlan0 -q -n -t 5 -T 3 -s /lab/dhcp-hook.sh > /tmp/wifi-dhcp.log 2>&1 || { state 'AUTENTICADO - FALHA AO OBTER IP'; exit 1; }
address=$(ifconfig wlan0 | sed -n 's/.*inet addr:\([^ ]*\).*/\1/p')
state "CONECTADO $address"
