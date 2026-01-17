// 3. ui/sequence/ServeSequenceActivity.kt
package com.example.PingPongapp.ui.sequence

import android.content.Intent
import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import com.example.PingPongapp.databinding.ActivityServeSequenceBinding

class ServeSequenceActivity : AppCompatActivity() {
    private lateinit var binding: ActivityServeSequenceBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityServeSequenceBinding.inflate(layoutInflater)
        setContentView(binding.root)

        binding.editSequenceButton.setOnClickListener {
            val intent = Intent(this, SequenceEditorActivity::class.java)
            startActivity(intent)
        }

        binding.startButton.setOnClickListener {
            // TODO: 读取序列并通过 BLE 执行发球动作
        }
    }
}

