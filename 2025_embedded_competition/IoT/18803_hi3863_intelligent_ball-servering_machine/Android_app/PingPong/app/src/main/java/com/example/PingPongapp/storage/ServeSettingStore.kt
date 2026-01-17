package com.example.PingPongapp.storage

import android.content.Context
import com.example.PingPongapp.model.ServeSetting
import com.google.gson.Gson
import com.google.gson.reflect.TypeToken

object ServeSettingStore {
    private const val PREF_KEY = "serve_settings"
    private val gson = Gson()

    fun save(context: Context, setting: ServeSetting) {
        val list = loadAll(context).toMutableList()
        list.add(setting)
        val json = gson.toJson(list)
        context.getSharedPreferences("serve_store", Context.MODE_PRIVATE)
            .edit().putString(PREF_KEY, json).apply()
    }

    fun loadAll(context: Context): List<ServeSetting> {
        val json = context.getSharedPreferences("serve_store", Context.MODE_PRIVATE)
            .getString(PREF_KEY, "[]")
        val type = object : TypeToken<List<ServeSetting>>() {}.type
        return gson.fromJson(json, type)
    }
}