#pragma once
#include <raylib.h>
#include <string>

class block
{
public:
	Vector3 position;
	int rotation;
	int blockID = 0;
	Model blockModel;
	long gridIndex = 0;//x + 200*z + 40000*y
	double size = 15;//for a normal block
	bool placed = true;

	block(Vector3 pos, int rot, int id, Model model)
	{
		position = pos;
		rotation = rot;
		blockID = id;
		blockModel = model;
	}
};

