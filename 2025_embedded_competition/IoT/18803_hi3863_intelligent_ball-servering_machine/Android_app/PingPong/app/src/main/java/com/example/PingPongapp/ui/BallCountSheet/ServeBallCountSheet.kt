package com.example.PingPongapp.ui.BallCountSheet

import android.content.Context
import android.os.Bundle
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import android.widget.Toast
import com.example.PingPongapp.R
import com.google.android.material.bottomsheet.BottomSheetDialogFragment

class ServeBallCountSheet(
    private val context: Context,
    private val onCountConfirmed: (Int) -> Unit
) : BottomSheetDialogFragment() {

    companion object {
        const val TAG = "ServeBallCountSheet"
    }

    override fun onCreateView(
        inflater: LayoutInflater, container: ViewGroup?,
        savedInstanceState: Bundle?
    ): View? {
        val view = inflater.inflate(R.layout.bottom_sheet_count, container, false)

        val editText = view.findViewById<EditText>(R.id.editTextCount)
        val confirmBtn = view.findViewById<Button>(R.id.buttonConfirm)
        val currentDisplay = view.findViewById<TextView?>(R.id.currentCountDisplay) // optional if you want to show current value

        confirmBtn.setOnClickListener {
            val input = editText.text.toString()
            val count = input.toIntOrNull()
            if (count != null && count >= 0) {
                onCountConfirmed(count)
                dismiss()
            } else {
                Toast.makeText(context, "请输入有效的发球数", Toast.LENGTH_SHORT).show()
            }
        }

        return view
    }
}