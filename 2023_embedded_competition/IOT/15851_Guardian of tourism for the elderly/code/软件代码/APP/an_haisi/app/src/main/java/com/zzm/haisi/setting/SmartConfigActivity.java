package com.zzm.haisi.setting;

import android.app.PendingIntent;
import android.content.Intent;
import android.content.IntentFilter;
import android.nfc.NdefMessage;
import android.nfc.NdefRecord;
import android.nfc.NfcAdapter;
import android.os.Bundle;
import android.os.Parcelable;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;

import androidx.appcompat.app.AppCompatActivity;

import com.zzm.haisi.R;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.SocketException;
import java.net.UnknownHostException;

;

public class SmartConfigActivity extends AppCompatActivity {
    private NfcAdapter nfcAdapter;
    private PendingIntent pendingIntent;
    private IntentFilter[] intentFilters;
    private EditText ssidText;
    private EditText passwdText;
    private Button button;
    DatagramSocket udp_ds = null;
    InetAddress serverAdder;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_smart_config);

        nfcAdapter = NfcAdapter.getDefaultAdapter(this);
        pendingIntent = PendingIntent.getActivity(this, 0, new Intent(this, getClass()).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP), PendingIntent.FLAG_IMMUTABLE);

        // 找到两个编辑框控件
        ssidText = findViewById(R.id.editText_ssid);
        passwdText = findViewById(R.id.editText_passwd);

        // 找到发送按钮控件
        button = findViewById(R.id.button_send);

        // 设置发送按钮点击事件监听器
        button.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                String ssid = ssidText.getText().toString();
                sendData(ssid);
            }
        });

    }

    @Override
    protected void onResume() {
        super.onResume();
        nfcAdapter.enableForegroundDispatch(this, pendingIntent, null, null);
    }

    @Override
    protected void onPause() {
        super.onPause();
        nfcAdapter.disableForegroundDispatch(this);
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);

        if (NfcAdapter.ACTION_NDEF_DISCOVERED.equals(intent.getAction())) {
            NdefMessage[] messages = getNdefMessages(intent);
            if (messages != null && messages.length > 0) {
                NdefRecord record = messages[0].getRecords()[0];
                String url = record.toString();
//                ssidText.set
            ssidText.setText(url);
                sendData(url); // 将获取到的URL发送给服务器或进行其他处理
            }
        }

    }

    private NdefMessage[] getNdefMessages(Intent intent) {
        // 从Intent中获取NDEF消息
        NdefMessage[] messages = null;
        if (NfcAdapter.ACTION_NDEF_DISCOVERED.equals(intent.getAction())) {
            Parcelable[] rawMessages = intent.getParcelableArrayExtra(NfcAdapter.EXTRA_NDEF_MESSAGES);
            if (rawMessages != null) {
                messages = new NdefMessage[rawMessages.length];
                for (int i = 0; i < rawMessages.length; i++) {
                    messages[i] = (NdefMessage) rawMessages[i];
                }
            }
        }
        return messages;
    }

    private void sendData(String data) {
        final String ssid = data;

        new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    String passwd = passwdText.getText().toString();

                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put("ssid", ssid);
                    jsonObject.put("passwd", passwd);

                    udp_ds = new DatagramSocket();
                    serverAdder = InetAddress.getByName("192.168.10.1");

                    DatagramPacket datagramPacket = new DatagramPacket(jsonObject.toString().getBytes(), jsonObject.toString().length(), serverAdder, 50001);
                    udp_ds.send(datagramPacket);
                } catch (SocketException e) {
                    e.printStackTrace();
                } catch (UnknownHostException e) {
                    e.printStackTrace();
                } catch (IOException e) {
                    e.printStackTrace();
                } catch (JSONException e) {
                    e.printStackTrace();
                } finally {
                    if (udp_ds != null) {
                        udp_ds.close();
                    }
                }
            }
        }).start();
    }
}
