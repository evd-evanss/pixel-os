#!/bin/sh
export PATH=/persist/browser/usr/bin:/bin:/sbin:/usr/bin:/usr/sbin
export LD_LIBRARY_PATH=/persist/browser/usr/lib
export HOME=/persist/browser-profile
export XDG_CACHE_HOME=/persist/browser-profile/cache
export FONTCONFIG_PATH=/persist/browser/etc/fonts
export FONTCONFIG_FILE=/persist/browser/etc/fonts/fonts.conf
export XKB_CONFIG_ROOT=/persist/browser/usr/share/X11/xkb
export SSL_CERT_FILE=/persist/browser/etc/ssl/certs/ca-certificates.crt
export DISPLAY=:0
umask 077
exec > /tmp/browser-start.log 2>&1
mkdir -p "$HOME/.dillo" "$XDG_CACHE_HOME" /tmp/.X11-unix /usr/share /usr/lib /etc
for item in 'usr/share/X11' 'usr/share/fonts' 'usr/share/fontconfig' 'usr/share/dillo' 'usr/lib/dillo' 'etc/fonts' 'etc/dillo' 'usr/bin/xkbcomp'; do
 [ -e "/persist/browser/$item" ] || continue
 [ -e "/$item" ] || [ -L "/$item" ] || /bin/busybox ln -s "/persist/browser/$item" "/$item"
done
cat > "$HOME/.dillo/dillorc" <<'CONFIG'
font_sans_serif="DejaVu Sans"
font_serif="DejaVu Sans"
font_monospace="DejaVu Sans Mono"
font_factor=1.2
show_tooltip=NO
CONFIG
if [ ! -S /tmp/.X11-unix/X0 ]; then
 /persist/browser/usr/bin/Xvfb :0 -screen 0 360x620x24 -nolisten tcp -ac -extension GLX -fp built-ins > /tmp/browser-xserver.log 2>&1 &
 printf '%s\n' "$!" > /tmp/browser-xserver.pid
fi
for n in $(seq 1 30); do [ -S /tmp/.X11-unix/X0 ] && break;sleep 1;done
[ -S /tmp/.X11-unix/X0 ] || { printf 'FALHA AO INICIAR NAVEGADOR\n' > /tmp/browser.state;exit 1; }
/persist/browser/usr/bin/dillo -f -g 360x620+0+0 https://example.org > /tmp/browser-engine.log 2>&1 &
printf '%s\n' "$!" > /tmp/browser-engine.pid
sleep 2
exec /lab/browser-bridge
