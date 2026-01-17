package com.sh;

import org.junit.jupiter.api.Test;
import org.springframework.boot.test.context.SpringBootTest;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

@SpringBootTest
public class StringTest {
    @Test
    public void test(){
        // 原始数据
        String data = "data_2.t1.txt=\"1.92\"\u001e\u001e\u001edata_2.t2.txt=\"1056.01\"\u001e\u001e\u001edata_2.t3.txt=\"0.00\"\u001e\u001e\u001edata_4.t9.txt=\"27.00\"\u001e\u001e\u001edata_4.t10.txt=\"14.20\"\u001e\u001e\u001edata_4.t11.txt=\"8.35\"\u001e\u001e\u001edata_4.t12.txt=\"8.35\"\u001e\u001e\u001edata_3.t5.txt=\"1538.00\"\u001e\u001e\u001edata_3.t6.txt=\"0.00\"\u001e\u001e\u001edata_2.t4.txt=\"-0.00\"";

        // 用分隔符 "\u001e\u001e\u001e" 拆分字符串
        String[] entries = data.split("\u001e\u001e\u001e");

        // 正则表达式模式，用于提取键值对中的数值
        Pattern pattern = Pattern.compile("=\"([^\"]+)\"");
        List<String> values = new ArrayList<>();

        for (String entry : entries) {
            Matcher matcher = pattern.matcher(entry);
            if (matcher.find()) {
                values.add(matcher.group(1));
            }
        }
        String ans=values.toString();
        // 输出结果
        System.out.println(ans);
    }
    @Test
    public void test1(){
        // 正则表达式：匹配被双引号包围的任意字符（非贪婪模式）
        Pattern pattern = Pattern.compile("\"([^\"]*)\"");
        Matcher matcher = pattern.matcher("t1.txt=\"1690.02\"");
        if (matcher.find()) {
            System.out.println(matcher.group(1)); // 返回第一个捕获组（即双引号内的内容）
        }
    }
}
