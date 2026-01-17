using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Networking;
using UnityEngine.UI;

public class postToDaka : MonoBehaviour
{
    public string serverURL = "http://121.36.195.184:9596/data_jilu";
    public string messageToSend;
    public Button sendButton;

    private void Start()
    {
        sendButton.onClick.AddListener(SendStringToServer);
    }

    public void SendStringToServer()
    {
        messageToSend = GameObject.Find("tiltle").GetComponent<Text>().text;
        StartCoroutine(SendString());
    }

    IEnumerator SendString()
    {
        UnityWebRequest request = UnityWebRequest.Post(serverURL, messageToSend);
        yield return request.SendWebRequest();

        if (request.isNetworkError || request.isHttpError)
        {
            Debug.LogError(request.error);
        }
        else
        {
            Debug.Log("String sent to server successfully!");
        }
    }
}
