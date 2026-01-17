package com.example.speakandlisten.network;

import com.example.speakandlisten.model.GetDiscernResultResponse;
import com.example.speakandlisten.model.GetTokenResponse;

import retrofit2.Call;
import retrofit2.http.Body;
import retrofit2.http.Field;
import retrofit2.http.FormUrlEncoded;
import retrofit2.http.Headers;
import retrofit2.http.POST;
import retrofit2.http.Path;
import retrofit2.http.Query;
import retrofit2.http.Url;

public interface ApiService {

    /**
     * 获取鉴权认证Token
     * @param grant_type 类型
     * @param client_id API Key
     * @param client_secret Secret Key
     * @return GetTokenResponse
     */
    @FormUrlEncoded
    @POST("/oauth/2.0/token")
    Call<GetTokenResponse> getToken(@Field("grant_type") String grant_type,
                                    @Field("client_id") String client_id,
                                    @Field("client_secret") String client_secret);

    /**
     * 获取图像识别结果
     * @param accessToken 获取鉴权认证Token
     * @param param 图片base64
     * @return JsonObject
     */
    @FormUrlEncoded
    @POST()
    @Headers("Content-Type:application/json")
    Call<GetDiscernResultResponse> getDiscernResult(@Url String accessToken,@Field("image") String param);
}
