#!/bin/sh
export PATH=/persist/browser/usr/bin:/bin:/sbin:/usr/bin:/usr/sbin
export LD_LIBRARY_PATH=/persist/browser/usr/lib
export SSL_CERT_FILE=/persist/browser/etc/ssl/certs/ca-certificates.crt
umask 077
state(){ printf '%s\n' "$1" > /tmp/web-reader.state; }
IFS= read -r url < /tmp/web-request
rm -f /tmp/web-request
case "$url" in http://*|https://*) ;; *) state 'ENDERECO INVALIDO';exit 1;; esac
state 'CARREGANDO PAGINA'
if ! /persist/browser/usr/bin/curl --fail --silent --show-error --location --max-time 25 --max-filesize 2097152 --proto '=http,https' --proto-redir '=http,https' --output /tmp/web-page.html -- "$url" > /tmp/web-fetch.log 2>&1; then state 'FALHA NA PAGINA - CONFIRA O WI-FI';exit 1;fi
if /lab/web-reader /tmp/web-page.html "$url" /tmp/web-document.tmp;then
 mv /tmp/web-document.tmp /tmp/web-document.bin
 state 'PAGINA CARREGADA - MODO LEITURA'
else state 'NAO FOI POSSIVEL LER A PAGINA';exit 1;fi
