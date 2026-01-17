package com.example.PingPongapp.ui.sequence

import android.os.Bundle
import android.util.Log
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.recyclerview.widget.LinearLayoutManager
import com.example.PingPongapp.databinding.ActivitySequenceEditorBinding
import com.example.PingPongapp.model.ServeSetting
import com.example.PingPongapp.model.ServeSequenceItem
import com.example.PingPongapp.storage.ServeSettingStore

class SequenceEditorActivity : AppCompatActivity() {
    private lateinit var binding: ActivitySequenceEditorBinding
    private val serveSettings = mutableListOf<ServeSequenceItem>()
    private lateinit var adapter: SequenceEditorAdapter

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivitySequenceEditorBinding.inflate(layoutInflater)
        setContentView(binding.root)

        adapter = SequenceEditorAdapter(serveSettings) {
            // 排序逻辑：选中的放前面，按选中顺序排序
            serveSettings.sortWith(
                compareByDescending<ServeSequenceItem> { it.selected }
                    .thenBy { it.selectedOrder }
            )
            adapter.notifyDataSetChanged()
        }

        binding.recyclerView.layoutManager = LinearLayoutManager(this)
        binding.recyclerView.adapter = adapter

        loadSavedSettings()

        binding.saveButton.setOnClickListener {
            val selectedItems = serveSettings.filter { it.selected }
            if (selectedItems.isEmpty()) {
                Toast.makeText(this, "请至少选择一个发球设置", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            Log.d("SequenceEditor", "选中了 ${selectedItems.size} 个设置")
            // TODO: 保存到 ViewModel 或传回上一界面
            Toast.makeText(this, "发球序列保存成功", Toast.LENGTH_SHORT).show()
            finish()
        }
    }

    private fun loadSavedSettings() {
        val saved: List<ServeSetting> = ServeSettingStore.loadAll(this)
        serveSettings.clear()
        serveSettings.addAll(saved.map { setting ->
            ServeSequenceItem(setting, 1, false, -1) // 默认未选，顺序 -1
        })

        Log.d("SequenceEditor", "读取设置数量：${serveSettings.size}")
        adapter.notifyDataSetChanged()
    }
}

