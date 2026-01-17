using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Networking;
public class LocalRequest : MonoBehaviour
{
    public static string responseText;

    void Start()
    {
        StartCoroutine(GetRequest("http://127.0.0.1:9596/b"));//向服务器地址发送请求
    }

    IEnumerator GetRequest(string url)
    {
        using (UnityWebRequest request = UnityWebRequest.Get(url))
        {
            yield return request.SendWebRequest();

            if (request.result == UnityWebRequest.Result.ConnectionError || request.result == UnityWebRequest.Result.ProtocolError)
            {
                Debug.LogError("Networking error: " + request.error);
            }
            else
            {
                responseText = request.downloadHandler.text;
                Debug.Log(responseText);
            }
        }
    }
}
