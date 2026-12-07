struct Cell {
	float p;
	std::vector<float> u;
	std::vector<int> pos;
	std::string cellType; // fluid, air, or solid
	int layer;

	Cell* neighbor1; // (x + 1, y, z)
	Cell* neighbor2; // (x, y + 1, z)
	Cell* neighbor3; // (x + 1, y + 1, z)
	Cell* neighbor4; // (x, y, z + 1)
	Cell* neighbor5; // (x + 1, y, z + 1)
	Cell* neighbor6; // (x, y + 1, z + 1)
	Cell* neighbor7; // (x + 1, y + 1, z + 1)

	bool neighbor1Exists = false;
	bool neighbor2Exists = false;
	bool neighbor3Exists = false;
	bool neighbor4Exists = false;
	bool neighbor5Exists = false;
	bool neighbor6Exists = false;
	bool neighbor7Exists = false;

	std::vector<float> temp;
	int tempInt; // For pressure solve

	Cell() {}

	Cell(std::vector<int> pos, std::string cellType, int layer, float p = 0.0f, std::vector<float> u = { 0.0f, 0.0f, 0.0f }) : p(p), u(u), pos(pos), cellType(cellType), layer(layer)
	{
	}
};

struct MarkerParticle {
	std::vector<float> pos;

	MarkerParticle(std::vector<float> pos) : pos(pos)
	{
	}
};