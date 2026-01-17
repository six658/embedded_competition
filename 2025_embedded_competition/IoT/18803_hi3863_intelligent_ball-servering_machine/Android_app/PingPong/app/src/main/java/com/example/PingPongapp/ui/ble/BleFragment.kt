package com.example.PingPongapp.ui.ble

import android.app.Activity
import android.bluetooth.BluetoothGattCharacteristic
import android.os.Build
import android.content.Context
import android.content.*
import android.os.Bundle
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.*
import androidx.appcompat.app.AlertDialog
import androidx.core.content.ContextCompat
import androidx.fragment.app.Fragment
import androidx.lifecycle.ViewModelProvider
import android.widget.EditText
import android.widget.Toast
import com.example.PingPongapp.model.ServeSetting
import com.example.PingPongapp.storage.ServeSettingStore
import com.example.PingPongapp.Constants
import com.example.PingPongapp.R
import com.example.PingPongapp.bluetooth.BLeDeviceServices
import com.example.PingPongapp.bluetooth.BluetoothDeviceListHelper
import com.example.PingPongapp.databinding.FragmentBleBinding
import com.example.PingPongapp.ui.bottomsheet.BleUpdateUuid
import com.example.PingPongapp.ui.BallCountSheet.ServeBallCountSheet
import com.google.android.material.floatingactionbutton.FloatingActionButton

class BleFragment : Fragment(), View.OnClickListener {
    private val TAG = "BLeFragmentActivity"
    private var _binding: FragmentBleBinding? = null
    private val binding get() = _binding!!

    private var mContext: Context? = null
    private lateinit var bleViewModel: BleViewModel
    private var bluetoothService: BLeDeviceServices? = null

    private var flatvalue: Int = 100
    private var vertical: Int = 90
    private var angleValue: Int = 0
    private var currentServeCount = 0

    private lateinit var seekBar: SeekBar
    private lateinit var angleTextView: TextView

    private lateinit var horizontalSeekBar: SeekBar
    private lateinit var horizontalAngleTextView: TextView  // 你可以复用一个TextView 或新增一个
    private var horizontalAngleValue: Int = 0
    private lateinit var connectionStatusTextView: TextView
    private val bleStatusReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context?, intent: Intent?) {
            when (intent?.action) {
                BLeDeviceServices.ACTION_GATT_CONNECTED -> {
                    connectionStatusTextView.text = "蓝牙连接状态：已连接"
                }
                BLeDeviceServices.ACTION_GATT_DISCONNECTED -> {
                    connectionStatusTextView.text = "蓝牙连接状态：未连接"
                }
            }
        }
    }



    private fun updateConnectionStatus() {
        val isConnected = BluetoothDeviceListHelper.isBleDeviceConnected()
        binding.bleConnectionStatus.text = if (isConnected) "已连接" else "未连接"
    }

    override fun onAttach(context: Context) {
        super.onAttach(context)
        if (context is Activity) {
            mContext = context
        }
    }

    override fun onDetach() {
        super.onDetach()
        mContext = null
    }

    override fun onCreateView(
        inflater: LayoutInflater,
        container: ViewGroup?,
        savedInstanceState: Bundle?
    ): View {
        bleViewModel = ViewModelProvider(this).get(BleViewModel::class.java)
        _binding = FragmentBleBinding.inflate(inflater, container, false)
        val root: View = binding.root

        // ========== ① 初始化连接状态 TextView ==========
        val connectionStatusTextView = binding.bleConnectionStatus  // 你 layout 中已有这个 TextView
        connectionStatusTextView.text = if (BluetoothDeviceListHelper.isBleDeviceConnected()) {
            "蓝牙连接状态：已连接"
        } else {
            "蓝牙连接状态：未连接"
        }

        // ========== ② 注册监听连接状态变化的广播 ==========
        val filter = IntentFilter().apply {
            addAction(BLeDeviceServices.ACTION_GATT_CONNECTED)
            addAction(BLeDeviceServices.ACTION_GATT_DISCONNECTED)
        }
        if (android.os.Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.TIRAMISU) {
            requireActivity().registerReceiver(
                bleStatusReceiver,
                filter,
                Context.RECEIVER_EXPORTED
            )
        } else {
            requireActivity().registerReceiver(bleStatusReceiver, filter)
        }

        initDataViewModel()
        initBtnOnClick()
        updateDeviceInfo()
        updateStartBtn()


        // 初始化 SeekBar 和角度显示 TextView
        seekBar = binding.bleAccDeAcc
        angleTextView = binding.angleValueText
        angleValue = 50
        seekBar.max = 100
        seekBar.progress = angleValue
        angleTextView.text = angleValue.toString()

        seekBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                angleValue = progress
                angleTextView.text = angleValue.toString()
                val message = "MB$angleValue"
                sendData(message.toByteArray(Charsets.UTF_8))
            }
            override fun onStartTrackingTouch(seekBar: SeekBar?) {}
            override fun onStopTrackingTouch(seekBar: SeekBar?) {}
        })

        horizontalSeekBar = binding.bleHorizontalSlider
        horizontalAngleTextView = binding.horizontalAngleValue  // 假设 id 是这个
        horizontalAngleValue = 90
        horizontalSeekBar.max = 180
        horizontalSeekBar.progress = horizontalAngleValue
        horizontalAngleTextView.text = horizontalAngleValue.toString()

        horizontalSeekBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                horizontalAngleValue = progress
                horizontalAngleTextView.text = horizontalAngleValue.toString()
                val message = "SC$horizontalAngleValue"  // 用 "SH" 表示水平方向
                sendData(message.toByteArray(Charsets.UTF_8))
            }

            override fun onStartTrackingTouch(seekBar: SeekBar?) {}
            override fun onStopTrackingTouch(seekBar: SeekBar?) {}
        })
        binding.saveServeSettingBtn.setOnClickListener {
            showSaveDialog()
        }


        return root
    }
    private fun showSaveDialog() {
        val editText = EditText(requireContext())
        editText.hint = "请输入设置名称"

        AlertDialog.Builder(requireContext())
            .setTitle("保存发球设置")
            .setView(editText)
            .setPositiveButton("保存") { _, _ ->
                val name = editText.text.toString().ifBlank { "未命名设置" }

                val setting = ServeSetting(
                    name = name,
                    angleX = horizontalAngleValue,
                    angleY = vertical,
                    power = angleValue,
                    spin = flatvalue
                )

                ServeSettingStore.save(requireContext(), setting)
                Toast.makeText(requireContext(), "设置已保存", Toast.LENGTH_SHORT).show()
            }
            .setNegativeButton("取消", null)
            .show()
    }

    private fun initRegisterReciever() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            mContext?.registerReceiver(
                gattUpdateReceiver,
                makeGattUpdateIntentFilter(),
                Context.RECEIVER_EXPORTED
            )
        } else {
            mContext?.registerReceiver(gattUpdateReceiver, makeGattUpdateIntentFilter())
        }


    }

    private fun initDataViewModel() {
        bleViewModel.deviceName.observe(viewLifecycleOwner) {
            binding.bleDeviceName.text = it
        }
        bleViewModel.deviceAddress.observe(viewLifecycleOwner) {
            binding.bleAddr.text = it
        }
//        bleViewModel.alertInd.observe(viewLifecycleOwner) {
//            binding.bleAlert.isChecked = it
//        }
        bleViewModel.startBtn.observe(viewLifecycleOwner) {
            val startBtn: ImageButton = binding.bleStartBtn
            if (it) {
                startBtn.setImageResource(R.drawable.state_start_img)
                startBtn.setBackgroundResource(R.drawable.round_start_btn)
            } else {
                startBtn.setImageResource(R.drawable.state_stop_img)
                startBtn.setBackgroundResource(R.drawable.round_stop_btn)
            }
        }
    }

    private fun connectToGattServer() {
        bluetoothService = BluetoothDeviceListHelper.getBleServiceClass()
        bluetoothService?.let { bluetooth ->
            if (!bluetooth.initializeBlAdaptor()) {
                println("$TAG: Unable to initialize Bluetooth")
            } else {
                BluetoothDeviceListHelper.selectedDeviceInfo?.let {
                    bluetooth.connect(it.addr)
                } ?: Toast.makeText(activity, "No Device is selected...", Toast.LENGTH_SHORT).show()
            }
        }
    }

    private fun disconnectGattServer() {
        bluetoothService = BluetoothDeviceListHelper.getBleServiceClass()
        bluetoothService?.let {
            if (!it.initializeBlAdaptor()) {
                println("$TAG: Unable to initialize Bluetooth")
            } else {
                it.disConnect()
            }
        }
    }

    private val gattUpdateReceiver: BroadcastReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) {
            when (intent.action) {
                BLeDeviceServices.ACTION_GATT_CONNECTED -> {
                    Toast.makeText(activity, "Device connected", Toast.LENGTH_SHORT).show()
                    updateStartBtn()
                }
                BLeDeviceServices.ACTION_GATT_DISCONNECTED -> {
                    Toast.makeText(activity, "Device disconnected", Toast.LENGTH_SHORT).show()
                    updateStartBtn()
                }
                BLeDeviceServices.ACTION_GATT_SERVICES_DISCOVERED -> {
                    BluetoothDeviceListHelper.updateCharacteristic()
                    setNotifyCharacteristic()
                }
                BLeDeviceServices.ACTION_DATA_AVAILABLE -> {
                    println("$TAG: Data is available ${intent.getStringExtra(Constants.DATA_KEY)}")
                }
            }
        }
    }

    private fun setNotifyCharacteristic() {
        val uuid = Constants.BLE_DEVICE_CHARACTERISTIC_UUID
        val chara = BluetoothDeviceListHelper.getCharacteristicsFormUUID(uuid)
        chara?.let {
            bluetoothService = BluetoothDeviceListHelper.getBleServiceClass()
            bluetoothService?.setCharacteristicNotification(it, true)
        }
    }

    private fun sendData(data: ByteArray) {
        val uuid = Constants.BLE_DEVICE_CHARACTERISTIC_UUID
        val chara = BluetoothDeviceListHelper.getCharacteristicsFormUUID(uuid)
        chara?.let {
            bluetoothService = BluetoothDeviceListHelper.getBleServiceClass()
            bluetoothService?.writeCharacteristic(it, data)
        }
    }

    private fun readCharacteristics() {
        val uuid = Constants.BLE_DEVICE_CHARACTERISTIC_UUID
        val chara = BluetoothDeviceListHelper.getCharacteristicsFormUUID(uuid)
        chara?.let {
            bluetoothService = BluetoothDeviceListHelper.getBleServiceClass()
            bluetoothService?.readCharacteristic(it)
        }
    }

    private fun makeGattUpdateIntentFilter(): IntentFilter? {
        return IntentFilter().apply {
            addAction(BLeDeviceServices.ACTION_GATT_CONNECTED)
            addAction(BLeDeviceServices.ACTION_GATT_DISCONNECTED)
            addAction(BLeDeviceServices.ACTION_GATT_SERVICES_DISCOVERED)
            addAction(BLeDeviceServices.ACTION_DATA_AVAILABLE)
        }
    }

    override fun onResume() {
        super.onResume()
        initRegisterReciever()
        updateConnectionStatus()
    }
    override fun onPause() {
        super.onPause()
        mContext?.unregisterReceiver(gattUpdateReceiver)
    }

    private fun updateDeviceInfo() {
        val device = BluetoothDeviceListHelper.selectedDeviceInfo
        if (device != null && device.isSelected) {
            bleViewModel.deviceAddress.value = "Device: ${device.addr}"
            bleViewModel.deviceName.value = "Addr: ${device.name}"
        } else {
            bleViewModel.deviceAddress.value = "Addr: YY"
            bleViewModel.deviceName.value = "Device: XX"
        }
    }

    private fun updateStartBtn() {
        bleViewModel.startBtn.value = BluetoothDeviceListHelper.isBleDeviceConnected()
    }

    override fun onClick(v: View?) {
        when (v?.id) {
            binding.bleStartBtn.id -> {
                if (BluetoothDeviceListHelper.isBleDeviceConnected()) {
                    showDialogForStopDataTransfer("Device Connection", "Do you want to close it ...?")
                } else {
                    connectToGattServer()
                }
            }
            binding.actionBleFrontBtn.id -> {
                vertical += 10
                sendData("SB$vertical".toByteArray(Charsets.UTF_8))
            }
            binding.actionBleBackBtn.id -> {
                vertical -= 10
                sendData("SB$vertical".toByteArray(Charsets.UTF_8))
            }
            binding.actionBleLeftBtn.id -> {
                flatvalue += 10
                sendData("SA$flatvalue".toByteArray(Charsets.UTF_8))
            }
            binding.actionBleRightBtn.id -> {
                flatvalue -= 10
                sendData("SA$flatvalue".toByteArray(Charsets.UTF_8))
            }
            binding.bleEditUuid.id -> openBottomSheet()
        }

        binding.btnSetCount.setOnClickListener {
            openBallCountBottomSheet()
        }
    }

    private fun openBottomSheet() {
        val modal = BleUpdateUuid(mContext!!)
        activity?.supportFragmentManager?.let { modal.show(it, BleUpdateUuid.TAG) }
    }

    private fun openBallCountBottomSheet() {
        val modal = ServeBallCountSheet(requireContext()) { count ->
            currentServeCount = count
            binding.ballCount.text = "$count" // 只更新数字部分
        }
        activity?.supportFragmentManager?.let { modal.show(it, ServeBallCountSheet.TAG) }
    }


    private fun initBtnOnClick() {
        binding.actionBleFrontBtn.setOnClickListener(this)
        binding.actionBleBackBtn.setOnClickListener(this)
        binding.actionBleLeftBtn.setOnClickListener(this)
        binding.actionBleRightBtn.setOnClickListener(this)
        binding.bleEditUuid.setOnClickListener(this)
    }

    private fun showDialogForStopDataTransfer(title: String, message: String) {
        mContext?.let {
            AlertDialog.Builder(it)
                .setTitle(title)
                .setMessage(message)
                .setPositiveButton("disconnect") { _, _ ->
                    disconnectGattServer()
                    updateStartBtn()
                }
                .setNegativeButton(android.R.string.cancel, null)
                .create().show()
        }
    }
    override fun onDestroyView() {
        super.onDestroyView()
        requireActivity().unregisterReceiver(bleStatusReceiver)
        _binding = null
    }

}














/*

 private var mGattCharacteristics:MutableList<BluetoothGattCharacteristic> = mutableListOf()
   private var isDeviceConnected:Boolean = false
 displayGattServices(bluetoothService?.getSupportedGattServices())

private fun displayGattServices(gattServices: List<BluetoothGattService?>?) {
            if (gattServices == null) return
            var uuid: String?
            //val unknownServiceString: String = resources.getString(R.string.unknown_service)
            //val unknownCharaString: String = resources.getString(R.string.unknown_characteristic)
            val gattServiceData: MutableList<HashMap<String, String>> = mutableListOf()
            val gattCharacteristicData: MutableList<ArrayList<HashMap<String, String>>> =
                mutableListOf()
            mGattCharacteristics = mutableListOf()

            // Loops through available GATT Services.
            gattServices.forEach { gattService ->
                val currentServiceData = HashMap<String, String>()
                uuid = gattService?.uuid.toString()

                println("UUID of service: $uuid")

                currentServiceData["NAME"] = Constants.getServiceAttr()["name"]!!
                currentServiceData["UUID"] = uuid!!
                gattServiceData += currentServiceData

                val gattCharacteristicGroupData: ArrayList<HashMap<String, String>> = arrayListOf()
                val gattCharacteristics = gattService?.characteristics
                val charas: MutableList<BluetoothGattCharacteristic> = mutableListOf()

                // Loops through available Characteristics.
                gattCharacteristics?.forEach { gattCharacteristic ->

                    charas += gattCharacteristic
                    val currentCharaData: HashMap<String, String> = hashMapOf()
                    uuid = gattCharacteristic.uuid.toString()

                    println("UUID of Characteristic: $uuid ")
                    println("WriteType of chara: ${gattCharacteristic.writeType}\n")
                    println("Descriptors: ${gattCharacteristic.getDescriptor(gattCharacteristic.uuid)}")
                    println("Descriptors list: \n${gattCharacteristic.descriptors.forEach { println("Descriptor uuid: ${it.uuid}\n") }}")

                    currentCharaData["NAME"] = Constants.getServiceAttr()["charas"]!!
                    currentCharaData["UUID"] = uuid!!
                    gattCharacteristicGroupData += currentCharaData
                }
                mGattCharacteristics += charas
                gattCharacteristicData += gattCharacteristicGroupData

            }


        //println("$TAG: Overall characteristics found: $mGattCharacteristics")

    }

*/