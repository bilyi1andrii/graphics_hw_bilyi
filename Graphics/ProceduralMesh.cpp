#include "GeometrySystem.h"


MeshCPU ProceduralMesh::Plane(float sizeX, float sizeZ, float tileU, float tileV)
{
    MeshCPU out;
    out.vertices.reserve(4);
    out.indices  = { 0, 2, 1, 0, 3, 2 };

    const float hx = sizeX * 0.5f;
    const float hz = sizeZ * 0.5f;

    // y = 0 plane, centered, UVs baked with tiling
    out.vertices.emplace_back( -hx, 0.0f, -hz, 0.0f,  0.0f );
    out.vertices.emplace_back(+hx, 0.0f, -hz, tileU, 0.0f);
    out.vertices.emplace_back(+hx, 0.0f, +hz, tileU, tileV );
    out.vertices.emplace_back(-hx, 0.0f, +hz, 0.0f,  tileV );

    return out;
}