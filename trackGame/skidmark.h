#pragma once

#include <raylib.h>
#include <raymath.h>
#include <vector>
#include <cstdlib>

struct Skidmark
{
    Vector3 start;
    Vector3 end;
    Color color;
    Vector3 up;
};


class SkidmarkRenderer
{
private:
    static constexpr int CHUNK_SIZE = 512;

    struct Chunk
    {
        Mesh mesh = {};
        int used = 0;
    };

    std::vector<Chunk> chunks;
    Material material = {};

    void createChunk()
    {
        Chunk chunk = {};

        Mesh& mesh = chunk.mesh;

        mesh.vertexCount = CHUNK_SIZE * 4;
        mesh.triangleCount = CHUNK_SIZE * 2;

        mesh.vertices = (float*)MemAlloc(
            mesh.vertexCount * 3 * sizeof(float));

        mesh.texcoords = (float*)MemAlloc(
            mesh.vertexCount * 2 * sizeof(float));

        mesh.indices = (unsigned short*)MemAlloc(
            mesh.triangleCount * 3 * sizeof(unsigned short));

        for (int i = 0; i < CHUNK_SIZE; i++)
        {
            int v = i * 4;
            int t = i * 6;

            // Texture coordinates
            float uv[] = {
                0, 0,
                1, 0,
                0, 1,
                1, 1
            };

            for (int j = 0; j < 8; j++)
                mesh.texcoords[i * 8 + j] = uv[j];

            // Two triangles
            unsigned short indices[] = {
                (unsigned short)(v),
                (unsigned short)(v + 1),
                (unsigned short)(v + 2),

                (unsigned short)(v + 1),
                (unsigned short)(v + 3),
                (unsigned short)(v + 2)
            };

            for (int j = 0; j < 6; j++)
                mesh.indices[t + j] = indices[j];
        }

        UploadMesh(&mesh, true);

        // Start with no visible triangles.
        mesh.triangleCount = 0;

        chunks.push_back(chunk);
    }

public:
    void Init(Texture2D texture)
    {
        material = LoadMaterialDefault();
        material.maps[MATERIAL_MAP_DIFFUSE].texture = texture;
    }

    void Add(const Skidmark& mark)
    {
        Vector3 difference = Vector3Subtract(mark.end, mark.start);

        if (Vector3LengthSqr(difference) < 0.000001f)
            return;

        Vector3 direction = Vector3Normalize(difference);

        Vector3 side = Vector3CrossProduct(mark.up, direction);

        if (Vector3LengthSqr(side) < 0.000001f)
            return;

        side = Vector3Normalize(side);

        float width = 0.28f;

        Vector3 offset = Vector3Scale(side, width * 0.5f);

        Vector3 p1 = Vector3Add(mark.start, offset);
        Vector3 p2 = Vector3Subtract(mark.start, offset);
        Vector3 p3 = Vector3Add(mark.end, offset);
        Vector3 p4 = Vector3Subtract(mark.end, offset);

        if (chunks.empty() || chunks.back().used >= CHUNK_SIZE)
            createChunk();

        Chunk& chunk = chunks.back();
        Mesh& mesh = chunk.mesh;

        int vertex = chunk.used * 4;
        int offset3 = vertex * 3;

        Vector3 positions[] = { p1, p2, p3, p4 };

        for (int i = 0; i < 4; i++)
        {
            mesh.vertices[offset3 + i * 3] = positions[i].x;
            mesh.vertices[offset3 + i * 3 + 1] = positions[i].y;
            mesh.vertices[offset3 + i * 3 + 2] = positions[i].z;
        }

        // Update only the four new vertices on the GPU.
        UpdateMeshBuffer(
            mesh,
            0,
            &mesh.vertices[offset3],
            4 * 3 * sizeof(float),
            offset3 * sizeof(float)
        );

        chunk.used++;

        mesh.triangleCount = chunk.used * 2;
    }

    void Draw()
    {
        for (Chunk& chunk : chunks)
        {
            if (chunk.used > 0)
                DrawMesh(chunk.mesh, material, MatrixIdentity());
        }
    }
    
    void Clear()
    {
        for (Chunk& chunk : chunks)
            UnloadMesh(chunk.mesh);

        chunks.clear();
    }

    void Unload()
    {
        for (Chunk& chunk : chunks)
            UnloadMesh(chunk.mesh);

        chunks.clear();

        UnloadMaterial(material);
    }
};
