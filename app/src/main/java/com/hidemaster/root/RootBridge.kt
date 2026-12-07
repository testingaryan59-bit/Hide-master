package com.hidemaster.root

import com.topjohnwu.superuser.Shell
import java.io.File

enum class RootType { MAGISK, APATCH, KSU, NONE }

class RootBridge {

    companion object {
        const val CONFIG_DIR = "/data/adb/hidemaster"
        const val PROFILES_DIR = "$CONFIG_DIR/profiles"
        const val MODULE_DIR = "/data/adb/modules/hidemaster"

        init {
            Shell.enableVerboseLogging = false
            Shell.setDefaultBuilder(
                Shell.Builder.create()
                    .setFlags(Shell.FLAG_REDIRECT_STDERR)
                    .setTimeout(10)
            )
        }
    }

    fun detectRootType(): RootType {
        val result = Shell.cmd(
            "[ -d /data/adb/magisk ] && echo MAGISK || " +
            "[ -f /data/adb/apatch/apatch ] && echo APATCH || " +
            "[ -d /data/adb/ksu ] && echo KSU || echo NONE"
        ).exec()
        return when (result.out.firstOrNull()?.trim()) {
            "MAGISK" -> RootType.MAGISK
            "APATCH" -> RootType.APATCH
            "KSU"    -> RootType.KSU
            else     -> RootType.NONE
        }
    }

    fun setAppHideEnabled(packageName: String, enabled: Boolean) {
        Shell.cmd("mkdir -p $PROFILES_DIR").exec()

        if (enabled) {
            // Write profile JSON
            val json = buildProfileJson(packageName)
            Shell.cmd(
                "echo '$json' > $PROFILES_DIR/$packageName.json",
                "chmod 600 $PROFILES_DIR/$packageName.json"
            ).exec()

            // Configure root framework deny list
            when (detectRootType()) {
                RootType.MAGISK -> {
                    Shell.cmd("magisk --denylist add $packageName").exec()
                    Shell.cmd("magisk --denylist add $packageName:*").exec()
                }
                RootType.APATCH -> {
                    Shell.cmd("apatch exclude add $packageName").exec()
                }
                RootType.KSU -> {
                    Shell.cmd("ksud module --umount-modules").exec()
                }
                else -> {}
            }
        } else {
            Shell.cmd("rm -f $PROFILES_DIR/$packageName.json").exec()
            when (detectRootType()) {
                RootType.MAGISK -> Shell.cmd("magisk --denylist rm $packageName").exec()
                RootType.APATCH -> Shell.cmd("apatch exclude remove $packageName").exec()
                else -> {}
            }
        }
    }

    fun isHideEnabled(packageName: String): Boolean {
        return File("$PROFILES_DIR/$packageName.json").exists()
    }

    fun checkPlayIntegrity(): String {
        val result = Shell.cmd(
            "cat /data/adb/hidemaster/integrity_status 2>/dev/null || echo UNKNOWN"
        ).exec()
        return result.out.firstOrNull() ?: "UNKNOWN"
    }

    private fun buildProfileJson(pkg: String): String {
        return """{
  "package": "$pkg",
  "enabled": true,
  "hide_root": true,
  "hide_packages": [
    "com.topjohnwu.magisk",
    "com.besome.apatch",
    "me.weishu.kernelsu",
    "io.github.lsposed.manager",
    "org.lsposed.manager"
  ],
  "spoof_props": {
    "ro.product.model": "moto g(40) fusion",
    "ro.product.manufacturer": "motorola",
    "ro.build.fingerprint": "motorola/hanoip_retail/hanoip:12/S2RI32.32-20-9-9-2/1591b-5bf47:user/release-keys",
    "ro.build.tags": "release-keys",
    "ro.debuggable": "0",
    "ro.secure": "1",
    "ro.build.type": "user"
  },
  "mount_isolate": true,
  "maps_filter": true,
  "fd_filter": true
}"""
    }
}
