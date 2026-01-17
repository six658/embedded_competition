using System;
using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class checktest : MonoBehaviour
{
    private void OnTriggerEnter(Collider other)
    {
        print(other.gameObject.name);
    }
}
