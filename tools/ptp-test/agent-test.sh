#!/usr/bin/env bash
# Run on a disposable guest with the current Photos package and its login job.
# VM_NAME=ptp tools/ptp-test/agent-test.sh FIXTURES
set -eu
HERE=$(dirname "$(readlink -f "$0")")
VM=$HERE/../vm
FIXTURES=$(realpath "$1")

vm() { "$VM/ssh.sh" "$@"; }
hmp() { python3 "$VM/qmp.py" hmp "$@"; }
plug() { hmp "device_add usb-mtp,bus=xhci.0,rootdir=$FIXTURES/phone,readonly=on,id=phone0"; }
unplug() { hmp "device_del phone0"; sleep 2; }
photos_running() { vm 'roster | grep -Fq "(application/x-vnd.airos-Photos)"'; }

settings='~/config/settings/Photos/agent'
vm "mkdir -p ~/config/settings/Photos; if test -e $settings; then cp $settings $settings.agent-test-save; fi"
cleanup() {
	hmp "device_del extra_keyboard" >/dev/null || true
	hmp "device_del phone0" >/dev/null || true
	vm "hey application/x-vnd.airos-Photos quit >/dev/null 2>&1; if test -e $settings.agent-test-save; then mv $settings.agent-test-save $settings; else rm -f $settings; fi"
}
trap cleanup EXIT

vm "hey application/x-vnd.airos-Photos quit >/dev/null 2>&1; echo 'open_on_connect false' >$settings"
plug
sleep 8
if photos_running; then echo "Photos opened with open_on_connect disabled"; exit 1; fi

vm "echo 'open_on_connect true' >$settings"
hmp "device_add usb-kbd,bus=xhci.0,id=extra_keyboard"
sleep 8
if photos_running; then echo "An unrelated USB arrival opened Photos"; exit 1; fi

unplug
plug
for attempt in {1..20}; do
	if photos_running; then break; fi
	sleep 1
done
photos_running || { echo "The new camera did not open Photos"; exit 1; }
for attempt in {1..20}; do
	if ! vm 'roster | grep -Fq "(application/x-vnd.airos-Photos-Agent)"'; then
		echo "Camera opened Photos and the agent exited"
		exit 0
	fi
	sleep 1
done
echo "The camera agent is still running"
exit 1
