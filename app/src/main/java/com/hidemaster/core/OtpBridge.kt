package com.hidemaster.core

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.provider.Telephony
import android.telephony.SmsMessage

// Real SIM se OTP capture karke target apps ko forward karta hai
class OtpBridge : BroadcastReceiver() {

    override fun onReceive(context: Context, intent: Intent) {
        if (Telephony.Sms.Intents.SMS_RECEIVED_ACTION == intent.action) {
            val messages = Telephony.Sms.Intents.getMessagesFromIntent(intent)
            for (msg in messages) {
                val body = msg.messageBody ?: continue
                val sender = msg.originatingAddress ?: continue
                // Store for apps to read
                saveSmsForApps(context, sender, body)
            }
        }
    }

    private fun saveSmsForApps(context: Context, sender: String, body: String) {
        val prefs = context.getSharedPreferences("otp_bridge", Context.MODE_PRIVATE)
        prefs.edit()
            .putString("last_sender", sender)
            .putString("last_body", body)
            .putLong("last_time", System.currentTimeMillis())
            .apply()
    }
}
