package com.zzm.haisi.setting;

import android.content.Intent;
import android.os.Bundle;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.fragment.app.Fragment;

import com.zzm.haisi.R;

public class SettingsFragment extends Fragment {

    @Nullable
    @Override
    public View onCreateView(@NonNull LayoutInflater inflater, @Nullable ViewGroup container,
                             @Nullable Bundle savedInstanceState) {
        // 注意这里要使用你的设置页面布局，假设为 fragment_settings
        return inflater.inflate(R.layout.fragment_settings, container, false);
    }

    @Override
    public void onViewCreated(@NonNull View view, @Nullable Bundle savedInstanceState) {
        super.onViewCreated(view, savedInstanceState);

        // 找到按钮控件
        Button smartConfigButton = view.findViewById(R.id.button_smart_config);
        Button userInfoButton = view.findViewById(R.id.button_user_info);
        Button sendlocationButton = view.findViewById(R.id.button_send_location);

        // 设置按钮点击事件监听器
        smartConfigButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                // 跳转到智能配网 Activity
                Intent intent = new Intent(getActivity(), SmartConfigActivity.class);
                startActivity(intent);
            }
        });

        userInfoButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                // 跳转到用户确认 Activity
                Intent intent = new Intent(getActivity(), UserInfoActivity.class);
                startActivity(intent);
            }
        });

        sendlocationButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                // 跳转到发送位置 Activity
                Intent intent = new Intent(getActivity(), SendLocationActivity.class);
                startActivity(intent);
            }
        });
    }
}

