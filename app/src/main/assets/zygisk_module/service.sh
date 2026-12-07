#!/system/bin/sh
MODDIR=${0%/*}

# Wait for boot
until [ "$(getprop sys.boot_completed)" = "1" ]; do
    sleep 1
done

# Update integrity status
INTEGRITY="UNKNOWN"
# TrickyStore / PlayIntegrity check can be added here
echo "$INTEGRITY" > /data/adb/hidemaster/integrity_status
chmod 644 /data/adb/hidemaster/integrity_status
