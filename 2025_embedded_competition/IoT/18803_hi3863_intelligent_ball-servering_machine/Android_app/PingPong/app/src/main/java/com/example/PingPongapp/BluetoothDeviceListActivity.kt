package com.example.PingPongapp

import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.le.BluetoothLeScanner
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanResult
import android.content.*
import android.os.*
import android.view.Menu
import android.view.MenuItem
import android.view.View
import android.view.View.OnClickListener
import android.widget.Button
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import androidx.annotation.RequiresApi
import androidx.appcompat.app.AlertDialog
import androidx.appcompat.app.AppCompatActivity
import androidx.cardview.widget.CardView
import androidx.navigation.ui.AppBarConfiguration
import com.example.PingPongapp.bluetooth.BluetoothDeviceInfo
import com.example.PingPongapp.bluetooth.BluetoothDeviceListHelper
import com.example.PingPongapp.databinding.ActivityBluetoothDeviceListBinding
import com.example.PingPongapp.bluetooth.BLeDeviceServices

class BluetoothDeviceListActivity : AppCompatActivity(), OnClickListener {//继承自AppCompatActivity的一个完整的activity类，用于扫描和选择蓝牙设备的页面逻辑实现，实现了 View.OnClickListener 接口，用于响应点击事件

    private lateinit var appBarConfiguration: AppBarConfiguration
    private lateinit var binding: ActivityBluetoothDeviceListBinding

    private val TAG = "BluetoothDeviceListActivity"
    private var bluetoothAdapter: BluetoothAdapter? = null//蓝牙适配器
    private var bluetoothLeScanner: BluetoothLeScanner? = null//蓝牙扫描器
    private var scanning = false

    private lateinit var pLinearLayout: LinearLayout//设备列表视图容器

    private val SCAN_PERIOD: Long = Constants.BLE_SCAN_PERIOD
    private val timerCallbackHandler = Handler(Looper.myLooper()!!)
    private lateinit var selectedDeviceAddress: String

    private var bleService: BLeDeviceServices? = null//用于绑定蓝牙服务类的对象
    //蓝牙服务绑定
    private val serviceConnection = object : ServiceConnection {
        override fun onServiceConnected(name: ComponentName?, service: IBinder?) {
            bleService = (service as BLeDeviceServices.LocalBinder).getService()
            bleService?.initializeBlAdaptor()
            bleService?.connect(selectedDeviceAddress)
        }

        override fun onServiceDisconnected(name: ComponentName?) {
            bleService = null
        }
    }

    private val eventHandler = Handler(Looper.myLooper()!!) {
        when (it.what) {
            Constants.DEVICE_FOUND_UPDATE -> {
                if (it.obj == Constants.ONE_DEVICE) {
                    println("One device added")
                } else if (it.obj == Constants.WHOLE_DEVICE_LIST) {
                    println("Whole device updated")
                }
            }

            Constants.DISCOVERY_MODE -> {
                // Handle discovery mode events
            }
        }
        return@Handler true
    }
    //接受蓝牙的扫描结果
    private val bluetoothUpdateReceiver: BroadcastReceiver = object : BroadcastReceiver() {
        @RequiresApi(Build.VERSION_CODES.TIRAMISU)
        override fun onReceive(context: Context, intent: Intent) {
            when (intent.action) {
                BluetoothDevice.ACTION_FOUND -> {
                    val device: BluetoothDevice? =
                        intent.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE, BluetoothDevice::class.java)
                    if (BluetoothDeviceListHelper.addDevice(device)) {
                        addView(device!!)
                    }
                }

                BluetoothAdapter.ACTION_DISCOVERY_STARTED -> {
                    scanning = true
                }

                BluetoothAdapter.ACTION_DISCOVERY_FINISHED -> {
                    scanning = false
                    Toast.makeText(this@BluetoothDeviceListActivity, "扫描结束，点击可重新开始", Toast.LENGTH_SHORT).show()
                }
            }
        }
    }
    //页面创建初始化
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityBluetoothDeviceListBinding.inflate(layoutInflater)
        setContentView(binding.root)
        setSupportActionBar(binding.deviceListToolbar)
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
        pLinearLayout = findViewById(R.id.device_list_layout)

        initHandler()
        initBleScanner()
        scanDevice()
    }

    private fun initHandler() {
        BluetoothDeviceListHelper.setActivityHandler(eventHandler)
    }

    private fun initBleScanner() {
        bluetoothAdapter = BluetoothDeviceListHelper.getAdaptor()
        bluetoothLeScanner = bluetoothAdapter?.bluetoothLeScanner
    }

    override fun onCreateOptionsMenu(menu: Menu): Boolean {
        menuInflater.inflate(R.menu.activity_bluetooth, menu)
        return true
    }

    override fun onOptionsItemSelected(item: MenuItem): Boolean {
        when (item.itemId) {
            R.id.action_startDisc -> scanDevice()
        }
        return super.onOptionsItemSelected(item)
    }

    private fun scanDevice() {
        if (BluetoothDeviceListHelper.getBluetoothStatus() && BluetoothDeviceListHelper.getPermissionStatus()) {
            clearView()
            clearDeviceList()

            val pairedDevices: MutableList<BluetoothDeviceInfo> = BluetoothDeviceListHelper.scanBluetoothPairedDevice()
            pairedDevices.forEach { addView(it.device!!) }

            if (!scanning) {
                timerCallbackHandler.postDelayed({
                    scanning = false
                    bluetoothLeScanner?.stopScan(leScanCallback)
                    startDeviceDiscovery()
                }, SCAN_PERIOD)
                scanning = true
                Toast.makeText(this, "开始扫描...", Toast.LENGTH_SHORT).show()
                bluetoothLeScanner?.startScan(leScanCallback)
            } else {
                Toast.makeText(this, "正在扫描中...", Toast.LENGTH_SHORT).show()
            }
        } else {
            Toast.makeText(this, "请开启蓝牙并授予权限", Toast.LENGTH_SHORT).show()
        }
    }

    private val leScanCallback: ScanCallback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            super.onScanResult(callbackType, result)
            try {
                if (BluetoothDeviceListHelper.addDevice(result.device)) {
                    addView(result.device)
                }
            } catch (e: Exception) {
                Toast.makeText(this@BluetoothDeviceListActivity, "添加设备失败: ${e.message}", Toast.LENGTH_SHORT).show()
            }
        }
    }

    private fun startDeviceDiscovery() {
        if (BluetoothDeviceListHelper.getBluetoothStatus() && BluetoothDeviceListHelper.getPermissionStatus()) {
            bluetoothAdapter?.let {
                if (it.isDiscovering) it.cancelDiscovery()
                it.startDiscovery()
                return
            }
        }
        Toast.makeText(this, "请开启蓝牙并授予权限", Toast.LENGTH_SHORT).show()
    }

    private fun updateCardView(devInfo: BluetoothDeviceInfo): CardView {
        val inflatedView: View = layoutInflater.inflate(R.layout.card_device, null)
        val pCardView: CardView = inflatedView.findViewById(R.id.device_card_view)

        pCardView.findViewById<TextView>(R.id.device_name).text = devInfo.name ?: "No name"
        pCardView.findViewById<TextView>(R.id.mac_addr).text = devInfo.addr
        pCardView.findViewById<Button>(R.id.conn_btn).setOnClickListener(this)

        if (devInfo.isSelected) {
            pCardView.findViewById<Button>(R.id.conn_btn).text = "deSelect"
            pCardView.tag = "deSelect"
        } else {
            pCardView.findViewById<Button>(R.id.conn_btn).text = "select"
            pCardView.tag = "select"
        }

        pCardView.setOnClickListener(this)
        return pCardView
    }

    override fun onClick(v: View?) {
        if (v?.id == R.id.device_card_view) {
            val name = v.findViewById<TextView>(R.id.device_name).text
            val macAddr = v.findViewById<TextView>(R.id.mac_addr).text.toString()
            val device = BluetoothDeviceListHelper.getDeviceByAddress(macAddr)

            if (device != null) {
                if (device.isSelected) {
                    showDialogForSocketDisConnect("BLE Device", "确定取消选择设备: $name？", device)
                } else {
                    dialogForTypeOfDevice(device)
                }
            } else {
                Toast.makeText(this, "设备无效", Toast.LENGTH_SHORT).show()
            }
        }
    }

    private fun selectDevice(d: BluetoothDeviceInfo, type: String?) {
        BluetoothDeviceListHelper.selectDevice(d, type)
        selectedDeviceAddress = d.addr
        val serviceIntent = Intent(this, BLeDeviceServices::class.java)
        bindService(serviceIntent, serviceConnection, Context.BIND_AUTO_CREATE)
        updateDeviceListView()
        Toast.makeText(this, "设备 ${d.name} 已选择", Toast.LENGTH_SHORT).show()
    }

    private fun updateDeviceListView() {
        clearView()
        BluetoothDeviceListHelper.getDeviceList().forEach {
            pLinearLayout.addView(updateCardView(it))
        }
    }

    private fun deSelectDevice(d: BluetoothDeviceInfo) {
        BluetoothDeviceListHelper.deSelectDevice(d)

        // 主动断开 BLE 连接
        bleService?.disConnect()

        // 解绑服务
        unbindService(serviceConnection)
        bleService = null

        updateDeviceListView()
    }


    private fun addView(d: BluetoothDevice) {
        pLinearLayout.addView(updateCardView(BluetoothDeviceInfo(d.name, d.address, d, false)))
    }

    private fun clearView() {
        pLinearLayout.removeAllViews()
    }

    private fun clearDeviceList() {
        BluetoothDeviceListHelper.clearAllAvailableDevices()
    }

    private fun showDialogForSocketDisConnect(title: String, message: String, d: BluetoothDeviceInfo) {
        AlertDialog.Builder(this)
            .setTitle(title)
            .setMessage(message)
            .setPositiveButton("取消选择") { _, _ -> deSelectDevice(d) }
            .setNegativeButton("取消", null)
            .create()
            .show()
    }

    private fun dialogForTypeOfDevice(d: BluetoothDeviceInfo?) {
        var selectedType: String? = ""
        val builder: AlertDialog.Builder = AlertDialog.Builder(this)
        builder.setTitle("选择设备类型")
            .setSingleChoiceItems(arrayOf("Classic Device", "Ble Device"), -1) { _, which ->
                selectedType = if (which == 0) "Classic" else "Ble"
            }
            .setPositiveButton("确定") { _, _ ->
                selectDevice(d!!, selectedType)
                val statusIntent = Intent("com.example.ACTION_BLE_CONNECTED")
                statusIntent.putExtra("deviceName", d.name)
                sendBroadcast(statusIntent)
            }
            .setNegativeButton("取消", null)
            .create()
            .show()
    }

    override fun onSupportNavigateUp(): Boolean {
        return super.onSupportNavigateUp()
    }

    @RequiresApi(Build.VERSION_CODES.O)
    override fun onResume() {
        super.onResume()
        initRegisterReceiver()
    }

    override fun onPause() {
        super.onPause()
        try {
            deRegisterReceiver()
        } catch (e: Exception) {
            println("$TAG: 取消注册广播失败")
        }
    }

    @RequiresApi(Build.VERSION_CODES.O)
    private fun initRegisterReceiver() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            registerReceiver(bluetoothUpdateReceiver, makeBlIntentFilter(), RECEIVER_EXPORTED)
        }
    }

    private fun deRegisterReceiver() {
        unregisterReceiver(bluetoothUpdateReceiver)
    }

    private fun makeBlIntentFilter(): IntentFilter {
        return IntentFilter().apply {
            addAction(BluetoothDevice.ACTION_FOUND)
            addAction(BluetoothAdapter.ACTION_DISCOVERY_STARTED)
            addAction(BluetoothAdapter.ACTION_DISCOVERY_FINISHED)
        }
    }
}
