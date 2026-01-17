using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Networking;
using System;
public class CarRequest : MonoBehaviour
{
    public string CarresponseText;
    public int xValue;
    public int yValue;
    public int carID;
    public int driverID;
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
                CarresponseText = request.downloadHandler.text;
                xValue = GetParameterValue(CarresponseText, "x");
                yValue = GetParameterValue(CarresponseText, "y");
                carID= GetParameterValue(CarresponseText, "carID");
                driverID= GetParameterValue(CarresponseText, "driverID");
            }
        }
    }
    //获取参数，输入：获取的字符串，和想要获取的参数
    private int GetParameterValue(string inputString, string parameterName)
    {
        int result = 0;

        // Find the start index of the parameter value
        int parameterStartIndex = inputString.IndexOf(parameterName + ":") + 2;

        // If the parameter couldn't be found, return 0
        if (parameterStartIndex == -1)
        {
            return 0;
        }

        // Find the end index of the parameter value
        int parameterEndIndex = inputString.IndexOf("/", parameterStartIndex);
        if (parameterEndIndex == -1)
        {
            parameterEndIndex = inputString.Length - 1;
        }

        // Get the parameter value as a string
        string parameterValueString = inputString.Substring(parameterStartIndex, parameterEndIndex - parameterStartIndex);

        // Try to parse the parameter value as an integer
        if (!Int32.TryParse(parameterValueString, out result))
        {
            // If the value couldn't be parsed as an integer, return 0
            result = 0;
        }

        return result;
    }
    // Update is called once per frame
    void Update()
    {
        
    }
}
