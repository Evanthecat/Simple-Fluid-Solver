#include "util.h"


// TODO: Switch to GLM
struct Cell {
	public:
		double p = 0.0;
		glm::vec3 u;
		glm::ivec3 pos;
		std::string cellType; // fluid, air, or solid
		int layer = 0;

		Cell* neighbor1 = nullptr; // (x + 1, y, z)
		Cell* neighbor2 = nullptr; // (x, y + 1, z)
		Cell* neighbor3 = nullptr; // (x + 1, y + 1, z)
		Cell* neighbor4 = nullptr; // (x, y, z + 1)
		Cell* neighbor5 = nullptr; // (x + 1, y, z + 1)
		Cell* neighbor6 = nullptr; // (x, y + 1, z + 1)
		Cell* neighbor7 = nullptr; // (x + 1, y + 1, z + 1)

		bool neighbor1Exists = false;
		bool neighbor2Exists = false;
		bool neighbor3Exists = false;
		bool neighbor4Exists = false;
		bool neighbor5Exists = false;
		bool neighbor6Exists = false;
		bool neighbor7Exists = false;

		glm::vec3 temp;
		int tempInt = 0; // For pressure solve

		Cell() {}

		Cell(glm::ivec3 pos, std::string cellType, int layer, double p = 0.0f, glm::vec3 u = { 0.0f, 0.0f, 0.0f }) : p(p), u(u), pos(pos), cellType(cellType), layer(layer)
		{}
};

struct MarkerParticle {
	glm::vec3 pos;
};