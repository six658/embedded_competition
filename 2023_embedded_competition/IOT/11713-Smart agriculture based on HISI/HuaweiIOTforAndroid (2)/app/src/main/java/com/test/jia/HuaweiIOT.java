package com.test.jia;

import android.util.Log;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.DataOutputStream;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.util.Map;
import java.util.Set;

import okhttp3.MediaType;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.RequestBody;
import okhttp3.Response;

public class HuaweiIOT {
    private static final String TAG = "HuaweiIOT";
    //请在下方完善信息
    String HUAWEINAME="**";           //华为账号名
    String IAMINAME="**";             //IAM账户名
    String IAMPASSWORD="**";          //IAM账户密码
    String project_id="**";           //产品ID
    String device_id="**";            //设备ID
    String service_id="**";           //服务ID
    String commands="**";             //命令名称
    String token="";
    public HuaweiIOT()throws Exception
    {
        token=gettoken();
    }
    public String getAtt(String att,String mode) throws Exception{
        String strurl="";
        if(mode=="shadow")  strurl="**"+"/v5/iot/%s/devices/%s/shadow";
        if(mode=="status")  strurl="**"+"/v5/iot/%s/devices/%s";
        strurl = String.format(strurl, project_id,device_id);

        URL url = new URL(strurl);
        HttpURLConnection urlCon = (HttpURLConnection)url.openConnection();
        urlCon.addRequestProperty("Content-Type", "application/json");
        urlCon.addRequestProperty("X-Auth-Token",token);
        urlCon.connect();

        InputStreamReader is = new InputStreamReader(urlCon.getInputStream());
        BufferedReader bufferedReader = new BufferedReader(is);
        StringBuffer strBuffer = new StringBuffer();
        String line = null;
        while ((line = bufferedReader.readLine()) != null) {
            strBuffer.append(line);
        }
        is.close();
        urlCon.disconnect();
        String result = strBuffer.toString();
        System.out.println(result);

        if(mode=="shadow")
        {
            ObjectMapper objectMapper = new ObjectMapper();
            JsonNode jsonNode = objectMapper.readValue(result, JsonNode.class);
            JsonNode tempNode = jsonNode.get("shadow").get(1).get("reported").get("properties").get(att);
            String attvaluestr ;
            if(tempNode==null){
                attvaluestr="0";
            }else {
                attvaluestr=tempNode.asText();
            }
            System.out.println(att+"=" + attvaluestr);
            return attvaluestr;
        }
        if(mode=="status")
        {
            ObjectMapper objectMapper = new ObjectMapper();
            JsonNode jsonNode = objectMapper.readValue(result, JsonNode.class);
            JsonNode statusNode = jsonNode.get("status");
            String statusstr = statusNode.asText();
            System.out.println("status = " + statusstr);
            return statusstr;
        }
        return "error";
    }

    public String openLight() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_light\",\"paras\":{\"Light\":\"ON\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "openLight: "+response);
        return "";
    }

    public String openBEEP() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_BEEP\",\"paras\":{\"BEEP\":\"ON\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "openLight: "+response);
        return "";
    }
    public String openPump() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_pump\",\"paras\":{\"pump\":\"ON\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "openLight: "+response);
        return "";
    }
    public String openMotor() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_Motor\",\"paras\":{\"Motor\":\"ON\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "openLight: "+response);
        return "";
    }

    public String CloseMotor() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_Motor\",\"paras\":{\"Motor\":\"OFF\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "CloseLight: "+response);
        return "";
    }
    public String ClosePump() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_pump\",\"paras\":{\"pump\":\"OFF\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "CloseLight: "+response);
        return "";
    }
    public String CloseLight() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_light\",\"paras\":{\"Light\":\"OFF\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "CloseLight: "+response);
        return "";
    }
    public String closeBEEP() throws Exception{
        OkHttpClient client = new OkHttpClient().newBuilder()
                .build();
        MediaType mediaType = MediaType.parse("text/plain");
        RequestBody body = RequestBody.create(mediaType, "{\"service_id\":\"smart_agriculture\",\"command_name\":\"house_Control_BEEP\",\"paras\":{\"BEEP\":\"OFF\"}}");
        Request request = new Request.Builder()
                .url("https://iotda.cn-north-4.myhuaweicloud.com/v5/iot/5fa277033d514c9989e4abc868587c6d/devices/630dd7b8ca846c14495270b7_20220905/commands")
                .method("POST", body)
                .addHeader("X-Auth-Token", token)
                .build();
        Response response = client.newCall(request).execute();
        Log.d(TAG, "openLight: "+response);
        return "";
    }

    public String gettoken( )throws Exception
    {
        String strurl="";
        strurl="https://iam.cn-north-4.myhuaweicloud.com"+"/v3/auth/tokens?nocatalog=false";
        String tokenstr="{"+"\""+"auth"+"\""+": {"+"\""+"identity"+"\""+": {"+"\""+"methods"+"\""+": ["+"\""+"password"+"\""+"],"+"\""+"password"+"\""+": {"+"\""+"user"+"\""+":{"+"\""+"domain\": {\"name\": \""+HUAWEINAME+"\"},\"name\": \""+IAMINAME+"\",\"password\": \""+IAMPASSWORD+"\"}}},\"scope\": {\"project\": {\"name\": \"cn-north-4\"}}}}";
        URL url = new URL(strurl);
        HttpURLConnection urlCon = (HttpURLConnection)url.openConnection();
        urlCon.addRequestProperty("Content-Type", "application/json;charset=utf8");

        urlCon.setDoOutput(true);
        urlCon.setRequestMethod("POST");
        urlCon.setUseCaches(false);
        urlCon.setInstanceFollowRedirects(true);
        urlCon.connect();


        BufferedWriter writer = new BufferedWriter(new OutputStreamWriter(urlCon.getOutputStream(),"UTF-8"));
        writer.write(tokenstr);
        writer.flush();
        writer.close();
        Map headers = urlCon.getHeaderFields();
        Set<String> keys = headers.keySet();
        /*for( String key : keys ){
            String val = urlCon.getHeaderField(key);
            System.out.println(key+"    "+val);
        }*/
        String token = urlCon.getHeaderField("X-Subject-Token");
        System.out.println("X-Subject-Token"+"："+token);
        return  token;
    }


}
