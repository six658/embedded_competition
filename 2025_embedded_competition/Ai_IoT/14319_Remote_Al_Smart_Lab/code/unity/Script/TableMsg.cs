using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class TableMsg : MonoBehaviour
{
    public string ip = "0";
    public Transform npcpos;
    GameObject npc;

    public void CreateNPC()
    {
        print("开始创建NPC");
        npc = Instantiate(Resources.Load<GameObject>("NPC"));
        npc.transform.position = npcpos.position;
        npc.transform.rotation = Quaternion.identity;
        
    }

    public void DeleteNPC()
    {
        if (npc != null)
        {
            Destroy(npc);

        }
    }
    
}
