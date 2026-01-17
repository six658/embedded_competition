package com.test.jia;

import android.os.Bundle;
import android.view.MenuItem;
import android.view.View;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;
import androidx.fragment.app.Fragment;
import androidx.fragment.app.FragmentManager;
import androidx.fragment.app.FragmentTransaction;

import com.google.android.material.bottomnavigation.BottomNavigationView;

public class MainActivity2 extends AppCompatActivity {
    private FragmentManager mFm;
    private FragmentTransaction mTransaction;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main2);
        initFragment();
        initListener();
    }

    private HomeFragment mHomeFragment;
    private MineFragment mMineFragment;
    private FacilityFragment mFacilityFragment;
    private FarmFragment mFarmFragment;

    private void initFragment() {
        mHomeFragment = new HomeFragment();
        mMineFragment = new MineFragment();
        mFacilityFragment = new FacilityFragment();
        mFarmFragment = new FarmFragment();
        mFm = getSupportFragmentManager();
        switchFragment(mHomeFragment);
    }


    private void initListener() {
        BottomNavigationView  mNavigationView= findViewById(R.id.bnv_main);

        mNavigationView.setOnNavigationItemSelectedListener(new BottomNavigationView.OnNavigationItemSelectedListener() {
            @Override
            public boolean onNavigationItemSelected(@NonNull MenuItem item) {
                if(item.getItemId()==R.id.homeFragment){
                    switchFragment (mHomeFragment);
                }else if(item.getItemId()==R.id.studyFragment){
                    switchFragment (mFacilityFragment);
                }else if(item.getItemId()==R.id.courseFragment){
                    switchFragment (mFarmFragment);
                }else if(item.getItemId()==R.id.mineFragment){
                    switchFragment (mMineFragment);
                }
                //返回true才有效果，表示我们消费使用了这个事件,终结事件传递,不然程序不给结果
                return true;
            }
        });
    }
    //上一次显示的Fragment
    private Fragment  lastOneFragment=null;
    private void switchFragment(Fragment fragment) {
        //每次切换一次fragment都需要开启一次开启事务和提交事务，不然会报错
        //开启事务
        //修改成add和hide的方式来控制Fragment的切换（避免每次切换都要重新加载界面）
        mTransaction = mFm.beginTransaction();
        if(!fragment.isAdded()){
            mTransaction.add(R.id.main_page_container,fragment);//只增加的话如果不隐藏的话所有fragment会出现在同一个界面
        }else {
            mTransaction.show(fragment);
        }
        if(lastOneFragment!=null&&lastOneFragment!=fragment){//避免重复点击一个导航栏会进行隐藏
            mTransaction.hide(lastOneFragment);
        }
        lastOneFragment=fragment;

        //切换fragment
        //mTransaction.replace(R.id.main_page_container,fragment);
        //提交事务(不提交无法看到Fragment)
        mTransaction.commit();
    }
}
