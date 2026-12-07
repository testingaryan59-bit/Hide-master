package com.hidemaster.ui

import android.content.pm.ApplicationInfo
import android.content.pm.PackageManager
import android.os.Bundle
import android.view.View
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.lifecycle.lifecycleScope
import androidx.recyclerview.widget.LinearLayoutManager
import com.hidemaster.core.ModuleInstaller
import com.hidemaster.root.RootBridge
import com.hidemaster.databinding.ActivityMainBinding
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private lateinit var rootBridge: RootBridge
    private lateinit var installer: ModuleInstaller
    private lateinit var adapter: AppListAdapter

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        rootBridge = RootBridge()
        installer = ModuleInstaller(this)

        setupUI()
        checkRootAndModuleStatus()
        loadApps()
    }

    private fun setupUI() {
        adapter = AppListAdapter(rootBridge) { pkg, enabled ->
            onAppToggled(pkg, enabled)
        }

        binding.rvApps.layoutManager = LinearLayoutManager(this)
        binding.rvApps.adapter = adapter

        binding.btnSetup.setOnClickListener {
            installModule()
        }

        binding.btnCheckIntegrity.setOnClickListener {
            checkIntegrity()
        }
    }

    private fun checkRootAndModuleStatus() {
        lifecycleScope.launch(Dispatchers.IO) {
            val rootType = rootBridge.detectRootType()
            val moduleInstalled = installer.isInstalled()
            val moduleActive = installer.isActive()

            withContext(Dispatchers.Main) {
                binding.tvRootStatus.text = "Root: $rootType"
                binding.tvModuleStatus.text = when {
                    !moduleInstalled -> "Module: Not Installed"
                    !moduleActive    -> "Module: Installed (Inactive - Reboot needed)"
                    else             -> "Module: Active ✓"
                }
                binding.btnSetup.text = if (moduleInstalled) "Reinstall Module" else "Install Module"
            }
        }
    }

    private fun loadApps() {
        lifecycleScope.launch(Dispatchers.IO) {
            val pm = packageManager
            val apps = pm.getInstalledApplications(PackageManager.GET_META_DATA)
                .filter { it.flags and ApplicationInfo.FLAG_SYSTEM == 0 }
                .sortedBy { pm.getApplicationLabel(it).toString() }

            withContext(Dispatchers.Main) {
                adapter.submitList(apps)
            }
        }
    }

    private fun installModule() {
        binding.btnSetup.isEnabled = false
        binding.progressBar.visibility = View.VISIBLE

        lifecycleScope.launch(Dispatchers.IO) {
            val success = installer.install { msg ->
                lifecycleScope.launch(Dispatchers.Main) {
                    binding.tvProgress.text = msg
                }
            }
            withContext(Dispatchers.Main) {
                binding.progressBar.visibility = View.GONE
                binding.btnSetup.isEnabled = true
                if (success) {
                    Toast.makeText(this@MainActivity,
                        "Module installed! Please reboot.", Toast.LENGTH_LONG).show()
                    checkRootAndModuleStatus()
                } else {
                    Toast.makeText(this@MainActivity,
                        "Installation failed. Check root access.", Toast.LENGTH_LONG).show()
                }
            }
        }
    }

    private fun onAppToggled(packageName: String, enabled: Boolean) {
        lifecycleScope.launch(Dispatchers.IO) {
            rootBridge.setAppHideEnabled(packageName, enabled)
        }
    }

    private fun checkIntegrity() {
        lifecycleScope.launch(Dispatchers.IO) {
            val result = rootBridge.checkPlayIntegrity()
            withContext(Dispatchers.Main) {
                binding.tvIntegrityStatus.text = "Integrity: $result"
            }
        }
    }
}
