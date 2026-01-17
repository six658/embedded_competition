package com.zzm.haisi;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.Toast;

import com.zzm.haisi.R;
import com.zzm.haisi.chart.LineChartActivity;
import com.zzm.haisi.chart.MessageActivity;
import com.zzm.haisi.chart.PieChartActivity;

import java.io.IOException;

import okhttp3.Call;
import okhttp3.Callback;
import okhttp3.FormBody;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.RequestBody;
import okhttp3.Response;

//public class LoginActivity extends Activity {
//
//    private EditText username;
//    private EditText password;
//    private Button loginButton;
//
//    @Override
//    protected void onCreate(Bundle savedInstanceState) {
//        super.onCreate(savedInstanceState);
//        setContentView(R.layout.activity_login);
//
//        username = findViewById(R.id.username);
//        password = findViewById(R.id.password);
//        loginButton = findViewById(R.id.login);
//
//        loginButton.setOnClickListener(new View.OnClickListener() {
//            @Override
//            public void onClick(View v) {
//                Log.d("LoginActivity", "Login button clicked");
//
//                // Here add code to start MapActivity
//                Intent intent = new Intent(LoginActivity.this, MessageActivity.class);
//                startActivity(intent);
//            }
//        });
//    }
//}


public class LoginActivity extends Activity {

    private EditText username;
    private EditText password;
    private Button loginButton;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_login);

        username = findViewById(R.id.username);
        password = findViewById(R.id.password);
        loginButton = findViewById(R.id.login);

        loginButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Log.d("LoginActivity", "Login button clicked");
                performLogin();
            }
        });
    }



    private void performLogin() {
        OkHttpClient client = new OkHttpClient();

        // 创建RequestBody
        RequestBody body = new FormBody.Builder()
                .add("账号", username.getText().toString())
                .add("密码", password.getText().toString())
                .build();

        Request request = new Request.Builder()
                .url("http://192.168.255.136:8080/login")
                .post(body)
                .build();

        client.newCall(request).enqueue(new Callback() {
            @Override
            public void onFailure(Call call, IOException e) {
                e.printStackTrace();
                Log.e("LoginActivity", "Network request error: " + e.getMessage());
            }

            @Override
            public void onResponse(Call call, final Response response) throws IOException {
                if (!response.isSuccessful()) {
                    Log.e("LoginActivity", "Server error: " + response.code());
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            Toast.makeText(LoginActivity.this, "登录失败", Toast.LENGTH_SHORT).show();
                        }
                    });
                } else {
                    // 登录成功
                    Log.d("LoginActivity", "Login successful");
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            Toast.makeText(LoginActivity.this, "登录成功", Toast.LENGTH_SHORT).show();

                            // Here add code to start MessageActivity
                            Intent intent = new Intent(LoginActivity.this, Main1Activity.class);
                            startActivity(intent);
                        }
                    });
                }
            }
        });
    }
}

