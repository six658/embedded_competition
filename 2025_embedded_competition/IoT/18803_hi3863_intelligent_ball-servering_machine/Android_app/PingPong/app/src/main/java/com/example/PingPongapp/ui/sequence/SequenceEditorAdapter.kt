package com.example.PingPongapp.ui.sequence
import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.recyclerview.widget.RecyclerView
import com.example.PingPongapp.databinding.ItemSequenceSettingBinding
import com.example.PingPongapp.model.ServeSequenceItem

class SequenceEditorAdapter(
    private val items: MutableList<ServeSequenceItem>,
    private val onSelectionChanged: () -> Unit
) : RecyclerView.Adapter<SequenceEditorAdapter.ViewHolder>() {

    private var selectionCounter = 0 //从 1 开始计数

    inner class ViewHolder(val binding: ItemSequenceSettingBinding) : RecyclerView.ViewHolder(binding.root)

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): ViewHolder {
        val binding = ItemSequenceSettingBinding.inflate(LayoutInflater.from(parent.context), parent, false)
        return ViewHolder(binding)
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int) {
        val item = items[position]

        // 设置 CheckBox 显示勾选顺序（如果选中）
        holder.binding.settingCheckBox.text =
            if (item.selected) "[${item.selectedOrder + 1}] ${item.setting.name}" else item.setting.name

        holder.binding.settingCheckBox.isChecked = item.selected
        holder.binding.settingCount.setText(item.count.toString())

        holder.binding.settingCheckBox.setOnCheckedChangeListener(null)
        holder.binding.settingCheckBox.setOnCheckedChangeListener { _, isChecked ->
            item.selected = isChecked
            if (isChecked) {
                item.selectedOrder = selectionCounter++
            } else {
                item.selectedOrder = -1
            }

            onSelectionChanged()
        }

        holder.binding.settingCount.setOnFocusChangeListener { _, _ ->
            item.count = holder.binding.settingCount.text.toString().toIntOrNull() ?: 1
        }
    }

    override fun getItemCount(): Int = items.size
}

