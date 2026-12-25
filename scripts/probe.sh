#!/bin/sh
uname -a
cat /etc/release
for tool in g++ cmake gmake qmake6 qmake-qt5 qmake pkg-config; do
  if command -v "$tool"; then "$tool" --version; else echo "$tool missing"; fi
done
for tool in pkg kstat prstat ps swap uptime df; do command -v "$tool" || echo "$tool missing"; done
ls -l /usr/include/kstat.h /usr/include/sys/procfs.h /usr/include/sys/swap.h /proc/$$/psinfo
if [ "$(uname -s)" = SunOS ]; then
  kstat -p cpu:0:sys | grep cpu_nsec
  kstat -p cpu_info | head
  swap -s
else
  echo "Native tests require SunOS"
  exit 1
fi
for path in /usr/bin/pfexec /usr/bin/svcs /usr/sbin/svcadm /usr/bin/df /usr/bin/iostat \
  /usr/sbin/zpool /usr/sbin/zfs /usr/bin/kstat /usr/sbin/ifconfig \
  /usr/sbin/dladm /usr/bin/netstat /usr/bin/ls /usr/bin/pkg
do
  if [ -x "$path" ]; then echo "Found $path"; else command -v "${path##*/}" || echo "Missing $path"; fi
done
if [ -x /usr/sbin/dtrace ]; then
  /usr/sbin/dtrace -V
else
  echo "DTrace unavailable"
fi
for log in /var/adm/messages /var/adm/loginlog /var/log/syslog /var/svc/log; do
  if [ -r "$log" ]; then echo "Readable $log"; else echo "Absent or restricted $log"; fi
done
