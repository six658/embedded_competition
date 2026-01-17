package com.example.PingPongapp.model


data class ServeSequenceItem(
    val setting: ServeSetting,
    var count: Int,
    var selected: Boolean = false,
    var selectedOrder: Int = -1
)
