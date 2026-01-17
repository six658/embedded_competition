using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Net;
using UnityEngine;
using UnityEngine.Networking;

[Serializable]
public class ApiResponse
{
    
    public string data;
}

public class TableNPCManager : MonoBehaviour
{
    //每个桌子都有自己的编号 如果轮询下来的npc编号和自己的编号相同 就放置npc
    private ApiResponse resobj;

    [SerializeField]public GameObject NPC;
    private Coroutine e;

    
    void Start()
    {
        e = StartCoroutine(GetTableHttp());
        
    }

    private void OnDestroy()
    {
        StopCoroutine(e);
       
    }

    
    // IEnumerator GetTableHttp()
    // {
    //     while (true)
    //     {
    //         yield return new WaitForSeconds(1);
    //
    //         try
    //         {
    //             HttpWebRequest req = WebRequest.Create(new Uri("http://121.41.93.88:9999/npc")) as HttpWebRequest;
    //
    //             req.Method = WebRequestMethods.Http.Get;
    //
    //             HttpWebResponse res = req.GetResponse() as HttpWebResponse;
    //
    //
    //             StreamReader reader = new StreamReader(res.GetResponseStream());
    //             string response = reader.ReadToEnd();
    //
    //             
    //             resobj = JsonUtility.FromJson<ApiResponse>(response);
    //         }
    //         catch (Exception exception)
    //         {
    //             Console.WriteLine(exception);
    //             
    //         }
    //
    //     
    //     
    //     
    //         // for (int i = 0; i < tables.Count; i++)
    //         // {
    //         //     
    //         //     tables[i].GetComponent<TableMsg>().DeleteNPC();
    //         //     if (Array.Exists(resobj.data, element => element == tables[i].gameObject.name))
    //         //     {
    //         //         tables[i].GetComponent<TableMsg>().CreateNPC();
    //         //
    //         //     }
    //         // }
    //         if (resobj.data == "1")
    //         {
    //             NPC.SetActive(true);
    //         }
    //         else
    //         {
    //             NPC.SetActive(false);
    //         }
    //         
    //     }
    //     
    //
    //
    // }
    
    IEnumerator GetTableHttp()
    {
        while (true)
        {
            yield return new WaitForSeconds(0.5f);

            using(UnityWebRequest webRequest = UnityWebRequest.Get("http://121.41.93.88:9999/npc"))
            {
                // 异步发送请求（不阻塞主线程）
                yield return webRequest.SendWebRequest();
            
                if (webRequest.result == UnityWebRequest.Result.Success)
                {
                    string response = webRequest.downloadHandler.text;
                    resobj = JsonUtility.FromJson<ApiResponse>(response);
                
                    // 更新NPC状态
                    if (resobj.data== "1")
                    {
                        NPC.SetActive(true);
                    }
                    else
                    {
                        NPC.SetActive(false);
                    }
                }
                else
                {
                    Debug.LogError($"Error: {webRequest.error}");
                }
            }
        }
    }

}
