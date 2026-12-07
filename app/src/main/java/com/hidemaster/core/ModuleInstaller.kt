package com.hidemaster.core

import android.content.Context
import com.topjohnwu.superuser.Shell
import java.io.File

class ModuleInstaller(private val context: Context) {

    companion object {
        const val MODULE_ID = "hidemaster"
        const val MODULE_PATH = "/data/adb/modules/$MODULE_ID"
    }

    fun install(onProgress: (String) -> Unit): Boolean {
        return try {
            onProgress("Extracting module files...")
            extractAssets()

            onProgress("Creating module directory...")
            Shell.cmd("mkdir -p $MODULE_PATH/zygisk").exec()

            onProgress("Copying module files...")
            val cacheModule = File(context.cacheDir, "zygisk_module")

            Shell.cmd(
                "cp -f ${cacheModule}/module.prop $MODULE_PATH/module.prop",
                "cp -f ${cacheModule}/service.sh $MODULE_PATH/service.sh",
                "cp -f ${cacheModule}/post-fs-data.sh $MODULE_PATH/post-fs-data.sh",
                "cp -f ${cacheModule}/zygisk/arm64-v8a.so $MODULE_PATH/zygisk/arm64-v8a.so",
                "cp -f ${cacheModule}/zygisk/armeabi-v7a.so $MODULE_PATH/zygisk/armeabi-v7a.so"
            ).exec()

            onProgress("Setting permissions...")
            Shell.cmd(
                "chmod 755 $MODULE_PATH/service.sh",
                "chmod 755 $MODULE_PATH/post-fs-data.sh",
                "chmod 644 $MODULE_PATH/module.prop",
                "chmod 644 $MODULE_PATH/zygisk/arm64-v8a.so",
                "chmod 644 $MODULE_PATH/zygisk/armeabi-v7a.so",
                "rm -f $MODULE_PATH/disable",
                "mkdir -p /data/adb/hidemaster/profiles",
                "chmod 700 /data/adb/hidemaster",
                "chmod 700 /data/adb/hidemaster/profiles"
            ).exec()

            onProgress("Module installed successfully!")
            true
        } catch (e: Exception) {
            onProgress("Error: ${e.message}")
            false
        }
    }

    private fun extractAssets() {
        val outDir = File(context.cacheDir, "zygisk_module")
        outDir.deleteRecursively()
        outDir.mkdirs()
        File(outDir, "zygisk").mkdirs()

        val assetFiles = listOf(
            "zygisk_module/module.prop",
            "zygisk_module/service.sh",
            "zygisk_module/post-fs-data.sh",
            "zygisk_module/zygisk/arm64-v8a.so",
            "zygisk_module/zygisk/armeabi-v7a.so"
        )

        for (assetPath in assetFiles) {
            val fileName = assetPath.removePrefix("zygisk_module/")
            val outFile = File(outDir, fileName)
            outFile.parentFile?.mkdirs()
            context.assets.open(assetPath).use { input ->
                outFile.outputStream().use { output ->
                    input.copyTo(output)
                }
            }
        }
    }

    fun isInstalled(): Boolean {
        return Shell.cmd("[ -f $MODULE_PATH/zygisk/arm64-v8a.so ] && echo yes || echo no")
            .exec().out.firstOrNull()?.trim() == "yes"
    }

    fun isActive(): Boolean {
        return Shell.cmd("[ -f $MODULE_PATH/disable ] && echo no || echo yes")
            .exec().out.firstOrNull()?.trim() == "yes"
    }
}
