#!/system/bin/sh
MODDIR=${0%/*}
CONFIG_DIR=/data/adb/hidemaster

# Create config dirs
mkdir -p $CONFIG_DIR/profiles
chmod 700 $CONFIG_DIR
chmod 700 $CONFIG_DIR/profiles

# Hide apatch proc entries from normal read
# (kernel-level entries handled by Zygisk hooks)
