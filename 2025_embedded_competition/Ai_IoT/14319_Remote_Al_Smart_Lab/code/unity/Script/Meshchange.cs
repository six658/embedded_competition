using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class Meshchange : MonoBehaviour
{
    // Start is called before the first frame update
    private Mesh mesh;
    void Start()
    {
        mesh = GetComponent<MeshFilter>().mesh;
        mesh.UploadMeshData(false);
    }

    // Update is called once per frame
    void Update()
    {
        
    }
}
