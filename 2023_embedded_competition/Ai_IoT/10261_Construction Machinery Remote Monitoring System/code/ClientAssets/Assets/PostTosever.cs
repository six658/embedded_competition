using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Networking;
using UnityEngine.UI;

public class PostTosever : MonoBehaviour
{
    public string serverURL = "http://121.36.195.184:9596/save_data";
    public string CarInputID;
    public string CardInputPosition;
    public string CarInputType;
    public string messageToSend;
    public Button sendButton;

    private void Start()
    {
        sendButton.onClick.AddListener(SendStringToServer);
    }

    public void SendStringToServer()
    {
        GameObject signInOb = GameObject.Find("signIn(Clone)");
        CarInputID=signInOb.transform.Find("CardID/CardID/CarInputID").GetComponent<Text>().text;
        CardInputPosition=signInOb.transform.Find("CardPosition/CardPosition/CardInputPosition").GetComponent<Text>().text;
        CarInputType=signInOb.transform.Find("CarType/CarType/CarInputType").GetComponent<Text>().text;
        messageToSend = CarInputType + "!" + CarInputID + "!" + "Î¬ÐÞÖÐ" + "!" + "¶¡Õæ" +"!"+ CardInputPosition +"!"+ "116.22,39.1" + ";";
        StartCoroutine(SendString());
        Destroy(signInOb);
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
