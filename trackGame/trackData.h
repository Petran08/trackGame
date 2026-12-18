#pragma once
#include <vector>
#include <iostream>
#include <string>
#include <fstream>
#include "block.h"

class trackData
{
public:
	std::vector<block> blocks;

	void readTrackFile(std::string fileName, Model modelList[10], unsigned char trackGrid[200][20][200], int gridLookup[200][20][200])
	{
		blocks.clear();
		int rot, id;
		int x, y, z;
		std::ifstream in(fileName);
		while (in >> x)
		{
			in >> y >> z >> rot >> id;
			block temp(Vector3{x * 10.0f, y * 2.5f, z * 10.0f}, rot, id, modelList[id]);
			blocks.push_back(temp);
			gridLookup[x][y][z] = blocks.size() - 1;
			trackGrid[x][y][z] = id;
		}

	}

	void saveTrackFile(std::string fileName, unsigned char trackGrid[200][20][200], int gridLookup[200][20][200])
	{
		std::ofstream out(fileName);
		for (int x = 0; x < 200; x++)
		{
			for (int y = 0; y < 20; y++)
			{
				for (int z = 0; z < 200; z++)
				{
					if (trackGrid[x][y][z] != 0)
					{
						long index = gridLookup[x][y][z];
						float angl;
						block temp = blocks[index];
						angl = temp.rotation;
						out << x << " " << y << " " << z << " " << angl << " " << int(trackGrid[x][y][z]) << '\n';
					}
				}
			}
		}
	}
};

