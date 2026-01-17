package com.example.PingPongapp.ui.sequence
import androidx.lifecycle.ViewModel
import com.example.PingPongapp.model.ServeSequenceItem

class ServeSequenceViewModel : ViewModel() {
    val sequence = mutableListOf<ServeSequenceItem>()
    var loopCount: Int = 1

    fun addItem(item: ServeSequenceItem) {
        sequence.add(item)
    }

    fun clear() {
        sequence.clear()
    }
}