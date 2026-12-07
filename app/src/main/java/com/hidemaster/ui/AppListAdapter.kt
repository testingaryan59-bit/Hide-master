package com.hidemaster.ui

import android.content.pm.ApplicationInfo
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.ImageView
import android.widget.Switch
import android.widget.TextView
import androidx.recyclerview.widget.DiffUtil
import androidx.recyclerview.widget.ListAdapter
import androidx.recyclerview.widget.RecyclerView
import com.hidemaster.R
import com.hidemaster.root.RootBridge

class AppListAdapter(
    private val rootBridge: RootBridge,
    private val onToggle: (String, Boolean) -> Unit
) : ListAdapter<ApplicationInfo, AppListAdapter.AppViewHolder>(DIFF) {

    companion object {
        val DIFF = object : DiffUtil.ItemCallback<ApplicationInfo>() {
            override fun areItemsTheSame(a: ApplicationInfo, b: ApplicationInfo) =
                a.packageName == b.packageName
            override fun areContentsTheSame(a: ApplicationInfo, b: ApplicationInfo) =
                a.packageName == b.packageName
        }
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): AppViewHolder {
        val v = LayoutInflater.from(parent.context)
            .inflate(R.layout.item_app, parent, false)
        return AppViewHolder(v)
    }

    override fun onBindViewHolder(holder: AppViewHolder, position: Int) {
        val info = getItem(position)
        val pm = holder.itemView.context.packageManager
        holder.bind(info, pm, rootBridge, onToggle)
    }

    class AppViewHolder(itemView: View) : RecyclerView.ViewHolder(itemView) {
        private val icon: ImageView = itemView.findViewById(R.id.ivAppIcon)
        private val name: TextView = itemView.findViewById(R.id.tvAppName)
        private val pkg: TextView = itemView.findViewById(R.id.tvPackageName)
        private val toggle: Switch = itemView.findViewById(R.id.switchHide)

        fun bind(
            info: ApplicationInfo,
            pm: android.content.pm.PackageManager,
            rootBridge: RootBridge,
            onToggle: (String, Boolean) -> Unit
        ) {
            icon.setImageDrawable(pm.getApplicationIcon(info))
            name.text = pm.getApplicationLabel(info).toString()
            pkg.text = info.packageName
            toggle.isChecked = rootBridge.isHideEnabled(info.packageName)
            toggle.setOnCheckedChangeListener { _, checked ->
                onToggle(info.packageName, checked)
            }
        }
    }
}
