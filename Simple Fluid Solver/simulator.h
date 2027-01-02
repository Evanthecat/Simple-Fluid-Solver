#include "classes.h"

// TODO: Make update() do the timestep thing and make the marker particles accessible via a helper function
// TODO: Cleanup class (it really is a mess)
// TODO: Add error checks like for uninit marker particles
// TODO: Learn better c++ practices for how to set "settings" for a class - maybe look into how Vulkan is designed
class Simulator
{
    public:
        // Equation 11 or Section 4.1 Step 1
        // Simulation data
        // TODO: Put hash function as input to hash map
        ska::flat_hash_map<int, std::unique_ptr<Cell>> grid;
    
        std::vector<MarkerParticle> markerParticles;

        // Constants
        double h = 1.0; // For now
    
        double tMax = 0.1; // TODO: Set to 0.1 to avoid error where cell velocity changes too much between when uMax is set (and the buffer region is allocated to the unordered map) and after the velocity changes due to pressure solve, gravity, etc.
        double tMin = 0.001;

        double kCFL = 1.0;
    
        double uMax = 0.0;
   
    
        int xMin = -5; // Arbitrarily large limits
        int xMax = 5;
        int yMin = -5;
        int yMax = 5;
        int zMin = -5;
        int zMax = 5;
    
        double g = 9.81;
    
        double kinematicViscosity = 0.0;
    
        double density = 1.0;
    
        double pAtm = 1.0; // TODO: Change later

        // Time
        double deltaT = 0.1;
        double remainingTimestep = 0.0;

        // Useful global values
        uint32_t fluidCellCount = 0;

        // Useful global constants
        int neighborOffsets[6][3]
        {
          { 1, 0, 0 },
          { 0, 1, 0 },
          { 0, 0, 1 },
          { -1, 0, 0 },
          { 0, -1, 0 },
          { 0, 0, -1 }
        };

        int forwardNeighborOffsets[7][3]
        {
            { 1, 0, 0 },
            { 0, 1, 0 },
            { 1, 1, 0 },
            { 0, 0, 1 },
            { 1, 0, 1 },
            { 0, 1, 1 },
            { 1, 1, 1 }
        };
    
        // Hash function from Section 3.1, Equation 10
        int hashFunction(int x, int y, int z) {
            return 541 * x + 79 * y + 31 * z;
        }
    
        // Assuming z is up/down
        glm::vec3 calculateViscosity(int x, int y, int z, double deltaT, double kinematicViscosity) {
            bool currentIsFluid = grid[hashFunction(x, y, z)]->cellType == FLUID;
            double sumX = 0.0;
    
            // TODO: Optimize this later and compact it
            // Calculate Laplacian
            if (grid.count(hashFunction(x + 1, y, z)))
            {
                if (currentIsFluid || grid[hashFunction(x + 1, y, z)]->cellType == FLUID)
                {
                    sumX += grid[hashFunction(x + 1, y, z)]->u.x;
                }
            }
            if (grid.count(hashFunction(x - 1, y, z)))
            {
                if (grid[hashFunction(x - 1, y, z)]->cellType == FLUID || grid.count(hashFunction(x - 2, y, z)) && 
                    grid[hashFunction(x - 2, y, z)]->cellType == FLUID)
                {
                    sumX += grid[hashFunction(x - 1, y, z)]->u.x;
                }
            }
            if (grid.count(hashFunction(x, y + 1, z)))
            {
                if (grid[hashFunction(x, y + 1, z)]->cellType == FLUID || grid.count(hashFunction(x - 1, y + 1, z)) && 
                    grid[hashFunction(x - 1, y + 1, z)]->cellType == FLUID)
                {
                    sumX += grid[hashFunction(x, y + 1, z)]->u.x;
                }
            }
            if (grid.count(hashFunction(x, y - 1, z)))
            {
                if (grid[hashFunction(x, y - 1, z)]->cellType == FLUID || grid.count(hashFunction(x - 1, y - 1, z)) && 
                    grid[hashFunction(x - 1, y - 1, z)]->cellType == FLUID)
                {
                    sumX += grid[hashFunction(x, y - 1, z)]->u.x;
                }
            }
            if (grid.count(hashFunction(x, y, z + 1)))
            {
                if (grid[hashFunction(x, y, z + 1)]->cellType == FLUID || grid.count(hashFunction(x - 1, y, z + 1)) && 
                    grid[hashFunction(x - 1, y, z + 1)]->cellType == FLUID)
                {
                    sumX += grid[hashFunction(x, y, z + 1)]->u.x;
                }
            }
            if (grid.count(hashFunction(x, y, z - 1)))
            {
                if (grid[hashFunction(x, y, z - 1)]->cellType == FLUID || grid.count(hashFunction(x - 1, y, z - 1)) && 
                    grid[hashFunction(x - 1, y, z - 1)]->cellType == FLUID)
                {
                    sumX += grid[hashFunction(x, y, z - 1)]->u.x;
                }
            }
    
            sumX -= 6 * grid[hashFunction(x, y, z)]->u.x;
    
            double sumY = 0.0;
    
            if (grid.count(hashFunction(x, y + 1, z)))
            {
                if (currentIsFluid || grid[hashFunction(x, y + 1, z)]->cellType == FLUID)
                {
                    sumY += grid[hashFunction(x, y + 1, z)]->u.y;
                }
            }
            if (grid.count(hashFunction(x, y - 1, z)))
            {
                if (grid[hashFunction(x, y - 1, z)]->cellType == FLUID || grid.count(hashFunction(x, y - 2, z)) && 
                    grid[hashFunction(x, y - 2, z)]->cellType == FLUID)
                {
                    sumY += grid[hashFunction(x, y - 1, z)]->u.y;
                }
            }
            if (grid.count(hashFunction(x + 1, y, z)))
            {
                if (grid[hashFunction(x + 1, y, z)]->cellType == FLUID || grid.count(hashFunction(x + 1, y - 1, z)) && 
                    grid[hashFunction(x + 1, y - 1, z)]->cellType == FLUID)
                {
                    sumY += grid[hashFunction(x + 1, y, z)]->u.y;
                }
            }
            if (grid.count(hashFunction(x - 1, y, z)))
            {
                if (grid[hashFunction(x - 1, y, z)]->cellType == FLUID || grid.count(hashFunction(x - 1, y - 1, z)) && 
                    grid[hashFunction(x - 1, y - 1, z)]->cellType == FLUID)
                {
                    sumY += grid[hashFunction(x - 1, y, z)]->u.y;
                }
            }
            if (grid.count(hashFunction(x, y, z + 1)))
            {
                if (grid[hashFunction(x, y, z + 1)]->cellType == FLUID || grid.count(hashFunction(x, y - 1, z + 1)) && 
                    grid[hashFunction(x, y - 1, z + 1)]->cellType == FLUID)
                {
                    sumY += grid[hashFunction(x, y, z + 1)]->u.y;
                }
            }
            if (grid.count(hashFunction(x, y, z - 1)))
            {
                if (grid[hashFunction(x, y, z - 1)]->cellType == FLUID || grid.count(hashFunction(x, y - 1, z - 1)) && 
                    grid[hashFunction(x, y - 1, z - 1)]->cellType == FLUID)
                {
                    sumY += grid[hashFunction(x, y, z - 1)]->u.y;
                }
            }
    
            sumY -= 6 * grid[hashFunction(x, y, z)]->u.y;
    
            double sumZ = 0.0;
    
            if (grid.count(hashFunction(x, y, z + 1)))
            {
                if (currentIsFluid || grid[hashFunction(x, y, z + 1)]->cellType == FLUID)
                {
                    sumZ += grid[hashFunction(x, y, z + 1)]->u.z;
                }
            }
            if (grid.count(hashFunction(x, y, z - 1)))
            {
                if (grid[hashFunction(x, y, z - 1)]->cellType == FLUID || grid.count(hashFunction(x, y, z - 2)) && 
                    grid[hashFunction(x, y, z - 2)]->cellType == FLUID)
                {
                    sumZ += grid[hashFunction(x, y, z - 1)]->u.z;
                }
            }
            if (grid.count(hashFunction(x + 1, y, z)))
            {
                if (grid[hashFunction(x + 1, y, z)]->cellType == FLUID || grid.count(hashFunction(x + 1, y, z - 1)) && 
                    grid[hashFunction(x + 1, y, z - 1)]->cellType == FLUID)
                {
                    sumZ += grid[hashFunction(x + 1, y, z)]->u.z;
                }
            }
            if (grid.count(hashFunction(x - 1, y, z)))
            {
                if (grid[hashFunction(x - 1, y, z)]->cellType == FLUID || grid.count(hashFunction(x - 1, y, z - 1)) && 
                    grid[hashFunction(x - 1, y, z - 1)]->cellType == FLUID)
                {
                    sumZ += grid[hashFunction(x - 1, y, z)]->u.z;
                }
            }
            if (grid.count(hashFunction(x, y + 1, z)))
            {
                if (grid[hashFunction(x, y + 1, z)]->cellType == FLUID || grid.count(hashFunction(x, y + 1, z - 1)) && 
                    grid[hashFunction(x, y + 1, z - 1)]->cellType == FLUID)
                {
                    sumZ += grid[hashFunction(x, y + 1, z)]->u.z;
                }
            }
            if (grid.count(hashFunction(x, y - 1, z)))
            {
                if (grid[hashFunction(x, y - 1, z)]->cellType == FLUID || grid.count(hashFunction(x, y - 1, z - 1)) && 
                    grid[hashFunction(x, y - 1, z - 1)]->cellType == FLUID)
                {
                    sumZ += grid[hashFunction(x, y - 1, z)]->u.z;
                }
            }
    
            sumZ -= 6 * grid[hashFunction(x, y, z)]->u.z;
    
            // Calculate added viscosity
            double addedViscosityX = deltaT * kinematicViscosity * sumX;
            double addedViscosityY = deltaT * kinematicViscosity * sumY;
            double addedViscosityZ = deltaT * kinematicViscosity * sumZ;
    
            return {addedViscosityX, addedViscosityY, addedViscosityZ};
        }
    
        // Trace a particle from point (x, y, z) for t time using RK2
        glm::vec3 traceParticle(double x, double y, double z, double t) {
            glm::vec3 V = getVelocity(x, y, z);
            V = getVelocity(x + 0.5 * t * V.x, y + 0.5 * t * V.y, z + 0.5 * t * V.z);
            return {x + V.x * t, y + V.y * t, z + V.z * t};
        }
    
        // Get the interpolated velocity at a point in space.
        glm::vec3 getVelocity(double x, double y, double z) {
            glm::vec3 V;
            V.x = getInterpolatedValue(x / h, y / h - 0.5, z / h - 0.5, 0);
            V.y = getInterpolatedValue(x / h - 0.5, y / h, z / h - 0.5, 1);
            V.z = getInterpolatedValue(x / h - 0.5, y / h - 0.5, z / h, 2);
            return V;
        }
    
        double getInterpolatedValue(double x, double y, double z, int index) {
            int i = static_cast<int>(floor(x));
            int j = static_cast<int>(floor(y));
            int k = static_cast<int>(floor(z));
    
            double sum = 0.0;
            double totalWeight = 0.0;

            // TODO: Potential bug with boundary velocities not being enforced on non-existent solid cells
            if (grid.count(hashFunction(i, j, k)))
            {
                sum += (i + 1 - x) * (j + 1 - y) * (k + 1 - z) * grid[hashFunction(i, j, k)]->u[index];
                totalWeight += (i + 1 - x) * (j + 1 - y) * (k + 1 - z);

                if (grid[hashFunction(i, j, k)]->neighbor1Exists)
                {
                    sum += (x - i) * (j + 1 - y) * (k + 1 - z) * grid[hashFunction(i, j, k)]->neighbor1->u[index];
                    totalWeight += (x - i) * (j + 1 - y) * (k + 1 - z);
                }

                if (grid[hashFunction(i, j, k)]->neighbor2Exists)
                {
                    sum += (i + 1 - x) * (y - j) * (k + 1 - z) * grid[hashFunction(i, j, k)]->neighbor2->u[index];
                    totalWeight += (i + 1 - x) * (y - j) * (k + 1 - z);
                }

                if (grid[hashFunction(i, j, k)]->neighbor3Exists)
                {
                    sum += (x - i) * (y - j) * (k + 1 - z) * grid[hashFunction(i, j, k)]->neighbor3->u[index];
                    totalWeight += (x - i) * (y - j) * (k + 1 - z);
                }

                if (grid[hashFunction(i, j, k)]->neighbor4Exists)
                {
                    sum += (i + 1 - x) * (j + 1 - y) * (z - k) * grid[hashFunction(i, j, k)]->neighbor4->u[index];
                    totalWeight += (i + 1 - x) * (j + 1 - y) * (z - k);
                }

                if (grid[hashFunction(i, j, k)]->neighbor5Exists)
                {
                    sum += (x - i) * (j + 1 - y) * (z - k) * grid[hashFunction(i, j, k)]->neighbor5->u[index];
                    totalWeight += (x - i) * (j + 1 - y) * (z - k);
                }

                if (grid[hashFunction(i, j, k)]->neighbor6Exists)
                {
                    sum += (i + 1 - x) * (y - j) * (z - k) * grid[hashFunction(i, j, k)]->neighbor6->u[index];
                    totalWeight += (i + 1 - x) * (y - j) * (z - k);
                }

                if (grid[hashFunction(i, j, k)]->neighbor7Exists)
                {
                    sum += (x - i) * (y - j) * (z - k) * grid[hashFunction(i, j, k)]->neighbor7->u[index];
                    totalWeight += (x - i) * (y - j) * (z - k);
                }
            }
            else {
                if (grid.count(hashFunction(i + 1, j, k)))
                {
                    sum += (x - i) * (j + 1 - y) * (k + 1 - z) * grid[hashFunction(i + 1, j, k)]->u[index];
                    totalWeight += (x - i) * (j + 1 - y) * (k + 1 - z);
                }

                if (grid.count(hashFunction(i, j + 1, k)))
                {
                    sum += (i + 1 - x) * (y - j) * (k + 1 - z) * grid[hashFunction(i, j + 1, k)]->u[index];
                    totalWeight += (i + 1 - x) * (y - j) * (k + 1 - z);
                }

                if (grid.count(hashFunction(i + 1, j + 1, k)))
                {
                    sum += (x - i) * (y - j) * (k + 1 - z) * grid[hashFunction(i + 1, j + 1, k)]->u[index];
                    totalWeight += (x - i) * (y - j) * (k + 1 - z);
                }

                if (grid.count(hashFunction(i, j, k + 1)))
                {
                    sum += (i + 1 - x) * (j + 1 - y) * (z - k) * grid[hashFunction(i, j, k + 1)]->u[index];
                    totalWeight += (i + 1 - x) * (j + 1 - y) * (z - k);
                }

                if (grid.count(hashFunction(i + 1, j, k + 1)))
                {
                    sum += (x - i) * (j + 1 - y) * (z - k) * grid[hashFunction(i + 1, j, k + 1)]->u[index];
                    totalWeight += (x - i) * (j + 1 - y) * (z - k);
                }

                if (grid.count(hashFunction(i, j + 1, k + 1)))
                {
                    sum += (i + 1 - x) * (y - j) * (z - k) * grid[hashFunction(i, j + 1, k + 1)]->u[index];
                    totalWeight += (i + 1 - x) * (y - j) * (z - k);
                }

                if (grid.count(hashFunction(i + 1, j + 1, k + 1)))
                {
                    sum += (x - i) * (y - j) * (z - k) * grid[hashFunction(i + 1, j + 1, k + 1)]->u[index];
                    totalWeight += (x - i) * (y - j) * (z - k);
                }
            }
    
            // Check for divide by zero error
            return totalWeight == 0 ? 0.0 : sum / totalWeight;
        }

        void init()
        {
            double margin = 0.25;
            double size = 10;
            double scale = 5;
            double gap = (1 - 2 * margin) * scale / size;

            // Add marker particles
            for (int i = 0; i < size; i++)
            {
                for (int j = 0; j < size; j++)
                {
                    for (int k = 0; k < size; k++)
                    {
                        MarkerParticle newParticle
                        {
                            { margin + gap * i, margin + gap * j, margin + gap * k }
                        };
                        markerParticles.push_back(newParticle);
                    }
                }
            }

            // First simulator step
            calculateTimestep();
            updateGrid();
            applyConvection();
            applyExternalForces();
            applyViscosity();
            calculatePressure();
            applyPressure();
            extrapolateFluidVelocities();
            setBoundaryVelocities();

            remainingTimestep = deltaT;
        }

        Simulator(
            double h,

            double tMax,
            double tMin,
            double kCFL,

            int xMin,
            int xMax,
            int yMin,
            int yMax,
            int zMin,
            int zMax,

            double g,

            double kinematicViscosity,

            double density,

            double pAtm
        )
        :   h(h),
            tMax(tMax),
            tMin(tMin),
            kCFL(kCFL),
            xMin(xMin),
            xMax(xMax),
            yMin(yMin),
            yMax(yMax),
            zMin(zMin),
            zMax(zMax)
        {
            init();
        }

        void calculateTimestep()
        {
            // Calculate the time step or Section 4.1 Step 1
            for (auto& cell : grid)
            {
                double cellVelocity = sqrt(pow(cell.second->u.x, 2) + pow(cell.second->u.y, 2) + pow(cell.second->u.z, 2));

                if (cellVelocity > uMax)
                {
                    uMax = cellVelocity;
                }
            }

            deltaT = kCFL * h / abs(uMax);
            deltaT = std::min(std::max(deltaT, tMin), tMax);
        }

        void updateGrid()
        {
            // Dynamic Grid Update or Section 4.1 Step 2
            for (auto& cell : grid)
            {
                cell.second->layer = -1;
            }

            // Update cells that currently have fluid in them
            for (auto& particle : markerParticles)
            {
                int particleCellX = static_cast<int>(std::floor(particle.pos.x));
                int particleCellY = static_cast<int>(std::floor(particle.pos.y)); // TODO: Also make sure that world/cell space choice is consistent
                int particleCellZ = static_cast<int>(std::floor(particle.pos.z));

                int cellKey = hashFunction(particleCellX, particleCellY, particleCellZ);

                if (!grid.count(cellKey))
                {
                    if (xMin <= particleCellX && particleCellX < xMax && yMin <= particleCellY && particleCellY < yMax && zMin <= particleCellZ && particleCellZ < zMax)
                    {
                        Cell* newCell = new Cell({ particleCellX, particleCellY, particleCellZ }, FLUID, 0);
                        grid.insert(std::make_pair(
                            cellKey,
                            std::unique_ptr<Cell>(newCell)
                        ));

                        // Update pointers
                        for (int i = 0; i < 7; i++)
                        {
                            int neighborX = particleCellX - forwardNeighborOffsets[i][0];
                            int neighborY = particleCellY - forwardNeighborOffsets[i][1];
                            int neighborZ = particleCellZ - forwardNeighborOffsets[i][2];

                            int neighborKey = hashFunction(neighborX, neighborY, neighborZ);

                            if (grid.count(neighborKey))
                            {
                                // TODO: Clean up these switch statements
                                switch (i)
                                {
                                case 0:
                                    grid[neighborKey]->neighbor1 = newCell;
                                    grid[neighborKey]->neighbor1Exists = true;
                                    break;
                                case 1:
                                    grid[neighborKey]->neighbor2 = newCell;
                                    grid[neighborKey]->neighbor2Exists = true;
                                    break;
                                case 2:
                                    grid[neighborKey]->neighbor3 = newCell;
                                    grid[neighborKey]->neighbor3Exists = true;
                                    break;
                                case 3:
                                    grid[neighborKey]->neighbor4 = newCell;
                                    grid[neighborKey]->neighbor4Exists = true;
                                    break;
                                case 4:
                                    grid[neighborKey]->neighbor5 = newCell;
                                    grid[neighborKey]->neighbor5Exists = true;
                                    break;
                                case 5:
                                    grid[neighborKey]->neighbor6 = newCell;
                                    grid[neighborKey]->neighbor6Exists = true;
                                    break;
                                case 6:
                                    grid[neighborKey]->neighbor7 = newCell;
                                    grid[neighborKey]->neighbor7Exists = true;
                                    break;

                                default:
                                    break;
                                }
                            }
                        }
                    }
                }
                else if (grid[cellKey]->cellType != SOLID)
                {
                    grid[cellKey]->cellType = FLUID;
                    grid[cellKey]->layer = 0;
                }
            }

            // Create a buffer zone around the fluid
            std::set<int> newCellKeys;

            for (int currentLayer = 1; currentLayer <= std::max(2, int(std::ceil(kCFL))); currentLayer++)
            {
                std::vector<std::pair<int, std::unique_ptr<Cell>>> newCellPairs;

                for (auto& cell : grid)
                {
                    if ((cell.second->cellType == SOLID) || cell.second->layer != currentLayer - 1)
                    {
                        continue;
                    }

                    for (int i = 0; i < 6; i++)
                    {
                        int neighborX = cell.second->pos.x + neighborOffsets[i][0];
                        int neighborY = cell.second->pos.y + neighborOffsets[i][1];
                        int neighborZ = cell.second->pos.z + neighborOffsets[i][2];

                        int neighborKey = hashFunction(neighborX, neighborY, neighborZ);

                        if (grid.count(neighborKey))
                        {
                            if (grid[neighborKey]->layer == -1 && grid[neighborKey]->cellType != SOLID) // TODO: solid cells do not persist here
                            {
                                grid[neighborKey]->cellType = AIR;
                                grid[neighborKey]->layer = currentLayer;
                            }
                        }
                        else {
                            // Avoid adding the same cell twice
                            if (newCellKeys.contains(neighborKey))
                            {
                                continue;
                            }

                            uint16_t newCellType = SOLID;
                            if (xMin <= neighborX && neighborX < xMax && yMin <= neighborY && neighborY < yMax && zMin <= neighborZ && neighborZ < zMax)
                            {
                                newCellType = AIR;
                            }

                            Cell* newCell = new Cell({ neighborX, neighborY, neighborZ }, newCellType, currentLayer);
                            newCellPairs.push_back(std::make_pair(
                                neighborKey,
                                std::unique_ptr<Cell>(newCell)
                            ));

                            newCellKeys.insert(neighborKey);

                            // Update pointers
                            // TODO: Abstract neighbor pointer updates
                            for (int j = 0; j < 7; j++)
                            {
                                int affectedX = neighborX - forwardNeighborOffsets[j][0];
                                int affectedY = neighborY - forwardNeighborOffsets[j][1];
                                int affectedZ = neighborZ - forwardNeighborOffsets[j][2];

                                int affectedKey = hashFunction(affectedX, affectedY, affectedZ);

                                if (grid.count(affectedKey))
                                {
                                    switch (j)
                                    {
                                    case 0:
                                        grid[affectedKey]->neighbor1 = newCell;
                                        grid[affectedKey]->neighbor1Exists = true;
                                        break;
                                    case 1:
                                        grid[affectedKey]->neighbor2 = newCell;
                                        grid[affectedKey]->neighbor2Exists = true;
                                        break;
                                    case 2:
                                        grid[affectedKey]->neighbor3 = newCell;
                                        grid[affectedKey]->neighbor3Exists = true;
                                        break;
                                    case 3:
                                        grid[affectedKey]->neighbor4 = newCell;
                                        grid[affectedKey]->neighbor4Exists = true;
                                        break;
                                    case 4:
                                        grid[affectedKey]->neighbor5 = newCell;
                                        grid[affectedKey]->neighbor5Exists = true;
                                        break;
                                    case 5:
                                        grid[affectedKey]->neighbor6 = newCell;
                                        grid[affectedKey]->neighbor6Exists = true;
                                        break;
                                    case 6:
                                        grid[affectedKey]->neighbor7 = newCell;
                                        grid[affectedKey]->neighbor7Exists = true;
                                        break;

                                    default:
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }

                grid.reserve(grid.size() + newCellPairs.size());
                for (auto& [index, cell] : newCellPairs)
                {
                    int cellX = cell->pos.x;
                    int cellY = cell->pos.y;
                    int cellZ = cell->pos.z;

                    grid.emplace(std::move(index), std::move(cell));

                    Cell* newCell = grid[hashFunction(cellX, cellY, cellZ)].get();

                    for (int i = 0; i < 7; i++)
                    {
                        int newNeighborX = cellX + forwardNeighborOffsets[i][0];
                        int newNeighborY = cellY + forwardNeighborOffsets[i][1];
                        int newNeighborZ = cellZ + forwardNeighborOffsets[i][2];

                        int newNeighborKey = hashFunction(newNeighborX, newNeighborY, newNeighborZ);

                        if (grid.count(newNeighborKey))
                        {
                            // TODO: Clean up these switch statements
                            switch (i)
                            {
                            case 0:
                                newCell->neighbor1 = grid[newNeighborKey].get();
                                newCell->neighbor1Exists = true;
                                break;
                            case 1:
                                newCell->neighbor2 = grid[newNeighborKey].get();
                                newCell->neighbor2Exists = true;
                                break;
                            case 2:
                                newCell->neighbor3 = grid[newNeighborKey].get();
                                newCell->neighbor3Exists = true;
                                break;
                            case 3:
                                newCell->neighbor4 = grid[newNeighborKey].get();
                                newCell->neighbor4Exists = true;
                                break;
                            case 4:
                                newCell->neighbor5 = grid[newNeighborKey].get();
                                newCell->neighbor5Exists = true;
                                break;
                            case 5:
                                newCell->neighbor6 = grid[newNeighborKey].get();
                                newCell->neighbor6Exists = true;
                                break;
                            case 6:
                                newCell->neighbor7 = grid[newNeighborKey].get();
                                newCell->neighbor7Exists = true;
                                break;

                            default:
                                break;
                            }
                        }

                        int affectedX = cellX - forwardNeighborOffsets[i][0];
                        int affectedY = cellY - forwardNeighborOffsets[i][1];
                        int affectedZ = cellZ - forwardNeighborOffsets[i][2];

                        int affectedKey = hashFunction(affectedX, affectedY, affectedZ);

                        if (grid.count(affectedKey))
                        {
                            switch (i)
                            {
                            case 0:
                                grid[affectedKey]->neighbor1 = newCell;
                                grid[affectedKey]->neighbor1Exists = true;
                                break;
                            case 1:
                                grid[affectedKey]->neighbor2 = newCell;
                                grid[affectedKey]->neighbor2Exists = true;
                                break;
                            case 2:
                                grid[affectedKey]->neighbor3 = newCell;
                                grid[affectedKey]->neighbor3Exists = true;
                                break;
                            case 3:
                                grid[affectedKey]->neighbor4 = newCell;
                                grid[affectedKey]->neighbor4Exists = true;
                                break;
                            case 4:
                                grid[affectedKey]->neighbor5 = newCell;
                                grid[affectedKey]->neighbor5Exists = true;
                                break;
                            case 5:
                                grid[affectedKey]->neighbor6 = newCell;
                                grid[affectedKey]->neighbor6Exists = true;
                                break;
                            case 6:
                                grid[affectedKey]->neighbor7 = newCell;
                                grid[affectedKey]->neighbor7Exists = true;
                                break;

                            default:
                                break;
                            }
                        }
                    }
                }
            }

            for (auto& cell : grid)
            {
                if (cell.second->layer == -1)
                {
                    // Remove pointers
                    for (int i = 0; i < 7; i++)
                    {
                        int affectedX = cell.second->pos.x - forwardNeighborOffsets[i][0];
                        int affectedY = cell.second->pos.y - forwardNeighborOffsets[i][1];
                        int affectedZ = cell.second->pos.z - forwardNeighborOffsets[i][2];

                        int affectedKey = hashFunction(affectedX, affectedY, affectedZ);

                        if (grid.count(affectedKey))
                        {
                            switch (i)
                            {
                            case 0:
                                grid[affectedKey]->neighbor1 = nullptr;
                                grid[affectedKey]->neighbor1Exists = false;
                                break;
                            case 1:
                                grid[affectedKey]->neighbor2 = nullptr;
                                grid[affectedKey]->neighbor2Exists = false;
                                break;
                            case 2:
                                grid[affectedKey]->neighbor3 = nullptr;
                                grid[affectedKey]->neighbor3Exists = false;
                                break;
                            case 3:
                                grid[affectedKey]->neighbor4 = nullptr;
                                grid[affectedKey]->neighbor4Exists = false;
                                break;
                            case 4:
                                grid[affectedKey]->neighbor5 = nullptr;
                                grid[affectedKey]->neighbor5Exists = false;
                                break;
                            case 5:
                                grid[affectedKey]->neighbor6 = nullptr;
                                grid[affectedKey]->neighbor6Exists = false;
                                break;
                            case 6:
                                grid[affectedKey]->neighbor7 = nullptr;
                                grid[affectedKey]->neighbor7Exists = false;
                                break;

                            default:
                                break;
                            }

                        }
                    }

                    grid.erase(cell.first);
                }
            }
        }

        void applyConvection()
        {
            // TODO: Optimize to get rid of lag spikes
            // Apply convection with backwards particle trace or Section 4.1 Step 3a
            for (auto& cell : grid)
            {
                if (cell.second->cellType == FLUID) // TODO: To me, this only makes since if we only update the cells that contain fluid, but it does not specify this directly
                {
                    // TODO: Fix mismatch between real location and cell indexes
                    // TODO: Assuming cell position represents to location of the minimum corner in "cell space"
                    glm::vec3 newParticlePos{};
                    newParticlePos.x = traceParticle(cell.second->pos.x, (cell.second->pos.y + 0.5) * h, (cell.second->pos.z + 0.5) * h, -deltaT).x;
                    newParticlePos.y = traceParticle((cell.second->pos.x + 0.5) * h, cell.second->pos.y * h, (cell.second->pos.z + 0.5) * h, -deltaT).y;
                    newParticlePos.z = traceParticle((cell.second->pos.x + 0.5) * h, (cell.second->pos.y + 0.5) * h, cell.second->pos.z, -deltaT).z;
                    cell.second->temp = getVelocity(newParticlePos.x, newParticlePos.y, newParticlePos.z);
                }
            }

            for (auto& cell : grid)
            {
                if (cell.second->cellType == FLUID)
                {
                    cell.second->u = cell.second->temp;
                }
            }
        }

        void applyExternalForces()
        {
            // Apply external forces or Section 4.1 Step 3b
            // Assuming that z is the up/down direction and that velocity components in air or solid celltypes but bordering fluids are to be affected
            for (auto& cell : grid)
            {
                if (cell.second->cellType == FLUID)
                {
                    cell.second->u.z -= g * deltaT;
                }
                else {
                    int neighborKey = hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1);

                    if (grid.count(neighborKey) && grid[neighborKey]->cellType == FLUID)
                    {
                        cell.second->u.z -= g * deltaT;
                    }
                }
            }
        }

        void applyViscosity()
        {
            // Apply viscosity or Section 4.1 Step 3c
            for (auto& cell : grid)
            {
                int x = cell.second->pos.x;
                int y = cell.second->pos.y;
                int z = cell.second->pos.z;

                cell.second->temp = calculateViscosity(x, y, z, deltaT, kinematicViscosity);
            }

            for (auto& cell : grid)
            {
                cell.second->u.x += cell.second->temp.x;
                cell.second->u.y += cell.second->temp.y;
                cell.second->u.z += cell.second->temp.z;
            }
        }

        void calculatePressure()
        {
            // TODO: Find number of fluid cells; could be optimized by doing this step in a previous operation.
            // Set cell indexes in tempInt
            fluidCellCount = 0;
            int i = 0;
            for (auto& cell : grid)
            {
                if (cell.second->cellType == FLUID)
                {
                    cell.second->tempInt = i;
                    i++;

                    fluidCellCount++;
                }
            }

            // Calculate pressure or Section 4.1 Step 3d
            Eigen::SparseMatrix<double> A(fluidCellCount, fluidCellCount); // row, column assuming a NxN matrix where N = # fluid cells TODO: maybe set a variable or something to store total cell count
            Eigen::VectorXd B(fluidCellCount), P(fluidCellCount); // TODO: IDK if it needs B(something)

            i = 0;
            for (auto& cell : grid)
            {
                if (cell.second->cellType != FLUID)
                {
                    continue;
                }

                int nonSolidNeighbors = 0;
                int airNeighbors = 0;

                // Fill A matrix
                for (int j = 0; j < 6; j++)
                {
                    int neighborX = cell.second->pos.x + neighborOffsets[j][0];
                    int neighborY = cell.second->pos.y + neighborOffsets[j][1];
                    int neighborZ = cell.second->pos.z + neighborOffsets[j][2];

                    if (!grid.count(hashFunction(neighborX, neighborY, neighborZ)))
                    {
                        continue;
                    }

                    if (grid[hashFunction(neighborX, neighborY, neighborZ)]->cellType != SOLID)
                    {
                        nonSolidNeighbors++;

                        if (grid[hashFunction(neighborX, neighborY, neighborZ)]->cellType == FLUID)
                        {
                            A.insert(i, grid[hashFunction(neighborX, neighborY, neighborZ)]->tempInt) = 1;
                        }
                        else { // if air
                            airNeighbors++;
                        }
                    }
                }

                A.insert(i, i) = -nonSolidNeighbors;

                // Fill B matrix
                // TODO: Can't rely on fluid cells having existing neighbors
                int currentCellX = cell.second->pos.x;
                int currentCellY = cell.second->pos.y;
                int currentCellZ = cell.second->pos.z;

                double divergence = 0.0;

                if (!grid.count(hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)) || 
                    grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->cellType != SOLID)
                {
                    divergence -= cell.second->u.x; 
                }
                if (grid.count(hashFunction(cell.second->pos.x + 1, cell.second->pos.y, cell.second->pos.z)) &&
                    grid[hashFunction(cell.second->pos.x + 1, cell.second->pos.y, cell.second->pos.z)]->cellType != SOLID)
                {
                    divergence += grid[hashFunction(currentCellX + 1, currentCellY, currentCellZ)]->u.x;
                }

                if (!grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)) ||
                    grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->cellType != SOLID)
                {
                    divergence -= cell.second->u.y;
                }
                if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y + 1, cell.second->pos.z)) &&
                    grid[hashFunction(cell.second->pos.x, cell.second->pos.y + 1, cell.second->pos.z)]->cellType != SOLID)
                {
                    divergence += grid[hashFunction(currentCellX, currentCellY + 1, currentCellZ)]->u.y;
                }

                if (!grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)) ||
                    grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->cellType != SOLID)
                {
                    divergence -= cell.second->u.z;
                }
                if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z + 1)) &&
                    grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z + 1)]->cellType != SOLID)
                {
                    divergence += grid[hashFunction(currentCellX, currentCellY, currentCellZ + 1)]->u.z;
                }

                B[i] = density * h / deltaT * divergence - airNeighbors * pAtm;

                i++;
            }
            Eigen::ConjugateGradient<Eigen::SparseMatrix<double>, Eigen::Lower | Eigen::Upper> cg;
            cg.compute(A);
            P = cg.solve(B);

            for (auto& cell : grid)
            {
                if (cell.second->cellType == FLUID)
                {
                    cell.second->p = P[cell.second->tempInt];
                }
                else if (cell.second->cellType == AIR)
                {
                    cell.second->p = pAtm;
                }
            }
        }

        void applyPressure()
        {
            // Apply pressure or Section 4.1 Step 3e
            // TODO: Maybe abstract pressure divergence
            //std::cout << (grid.count(hashFunction(0, 0, -5)) && grid[hashFunction(0, 0, -5)]->cellType == FLUID) << std::endl;
            for (auto& cell : grid)
            {
                if (cell.second->cellType == FLUID)
                {
                    if (grid.count(hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)))
                    {
                        if (grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->cellType != SOLID)
                        {
                            cell.second->u.x -= deltaT / (density * h) * (
                                cell.second->p - grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->p);
                            //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " x " << deltaT / (density * h) * (
                            //    cell.second->p - grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->p) << std::endl;
                        }
                    }
                    else {
                        cell.second->u.x -= deltaT / (density * h) * cell.second->p;
                        //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " x " << deltaT / (density * h) * cell.second->p << std::endl;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)))
                    {
                        if (grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->cellType != SOLID)
                        {
                            cell.second->u.y -= deltaT / (density * h) * (
                                cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->p);
                            //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " y " << deltaT / (density * h) * (
                            //    cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->p) << std::endl;
                        }
                    }
                    else {
                        cell.second->u.y -= deltaT / (density * h) * cell.second->p;
                        //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " y " << deltaT / (density * h) * cell.second->p << std::endl;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)))
                    {
                        if (grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->cellType != SOLID)
                        {
                            cell.second->u.z -= deltaT / (density * h) * (
                                cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->p);
                            //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " z " << deltaT / (density * h) * (
                            //    cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->p) << std::endl;
                        }
                    }
                    else {
                        cell.second->u.z -= deltaT / (density * h) * cell.second->p;
                        //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " z " << deltaT / (density * h) * cell.second->p << std::endl;
                    }
                }
                else if (cell.second->cellType == AIR)
                {
                    if (grid.count(hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)) &&
                        grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->cellType == SOLID)
                    {
                        cell.second->u.x -= deltaT / (density * h) * (
                            cell.second->p - grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->p);
                        //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " x " << deltaT / (density * h) * (
                        //    cell.second->p - grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->p) << std::endl;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)) &&
                        grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->cellType == SOLID)
                    {
                        cell.second->u.y -= deltaT / (density * h) * (
                            cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->p);
                        //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " y " << deltaT / (density * h) * (
                        //    cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->p) << std::endl;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)) &&
                        grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->cellType == SOLID)
                    {
                        cell.second->u.z -= deltaT / (density * h) * (
                            cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->p);
                        //std::cout << cell.second->pos.x << " " << cell.second->pos.y << " " << cell.second->pos.z << " z " << deltaT / (density * h) * (
                        //    cell.second->p - grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->p) << std::endl;
                    }
                }
            }
        }

        void extrapolateFluidVelocities()
        {
            // Extrapolate fluid velocities into surrounding cells or Section 4.1 Step 3f
            for (auto& cell : grid)
            {
                cell.second->layer = cell.second->cellType == FLUID ? 0 : -1;
            }

            // Assuming "to" means inclusive
            for (int i = 1; i <= std::max(2, int(std::ceil(kCFL))); i++)
            {
                for (auto& cell : grid)
                {
                    if (cell.second->layer != -1)
                    {
                        continue;
                    }

                    // Assuming neighbors means the six cells directly neighboring the current cell
                    int neighborCount = 0;
                    glm::vec3 totalNeighborVelocity = { 0.0, 0.0, 0 };

                    for (int j = 0; j < 6; j++)
                    {
                        int neighborX = cell.second->pos.x + neighborOffsets[j][0];
                        int neighborY = cell.second->pos.y + neighborOffsets[j][1];
                        int neighborZ = cell.second->pos.z + neighborOffsets[j][2];

                        if (!grid.count(hashFunction(neighborX, neighborY, neighborZ)))
                        {
                            continue;
                        }

                        Cell* neighbor = grid[hashFunction(neighborX, neighborY, neighborZ)].get();

                        if (neighbor->layer == i - 1)
                        {
                            totalNeighborVelocity += neighbor->u;
                            neighborCount++;
                        }
                    }

                    if (neighborCount > 0)
                    {
                        if (!grid.count(hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)) || grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->cellType != FLUID)
                        {
                            cell.second->u.x = totalNeighborVelocity.x / neighborCount;
                        }
                        if (!grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)) || grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->cellType != FLUID)
                        {
                            cell.second->u.y = totalNeighborVelocity.y / neighborCount;
                        }
                        if (!grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)) || grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->cellType != FLUID)
                        {
                            cell.second->u.z = totalNeighborVelocity.z / neighborCount;
                        }

                        cell.second->layer = i;
                    }
                }
            }
        }

        void setBoundaryVelocities()
        {
            // Set the velocities of solid cells or Section 4.1 Step 3g
            // Assuming boundary cells always only have one side exposed to air or fluid
            for (auto& cell : grid)
            {
                if (cell.second->cellType != SOLID)
                {
                    if (grid.count(hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)) && 
                        grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->cellType == SOLID && 
                        cell.second->u.x < 0) 
                    {
                        cell.second->u.x = 0.0;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)) && 
                        grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->cellType == SOLID &&
                        cell.second->u.y < 0)
                    {
                        cell.second->u.y = 0.0;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)) &&
                        grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->cellType == SOLID &&
                        cell.second->u.z < 0)
                    {
                        cell.second->u.z = 0.0;
                    }
                }
                else {
                    // TODO: Abstract or optimize this long expression
                    if (grid.count(hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)) &&
                        grid[hashFunction(cell.second->pos.x - 1, cell.second->pos.y, cell.second->pos.z)]->cellType != SOLID &&
                        cell.second->u.x > 0)
                    {
                        cell.second->u.x = 0.0;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)) &&
                        grid[hashFunction(cell.second->pos.x, cell.second->pos.y - 1, cell.second->pos.z)]->cellType != SOLID &&
                        cell.second->u.y > 0)
                    {
                        cell.second->u.y = 0.0;
                    }
                    if (grid.count(hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)) &&
                        grid[hashFunction(cell.second->pos.x, cell.second->pos.y, cell.second->pos.z - 1)]->cellType != SOLID &&
                        cell.second->u.z > 0)
                    {
                        cell.second->u.z = 0.0;
                    }
                }
            }
        }

        void moveMarkerParticles(double timestep)
        {
            // Move the marker particles through the velocity field or Section 4.1 Step 4
            for (auto& particle : markerParticles)
            {
                particle.pos = traceParticle(particle.pos.x, particle.pos.y, particle.pos.z, timestep);
            }
        }

        void update(double timeElapsed)
        {
            // TODO: Fix syncing code to stop read error - should be functionally the same as calling the old function repeatedly
            if (remainingTimestep <= timeElapsed)
            {
                // Advect marker particles by remainingTimestep
                moveMarkerParticles(remainingTimestep);

                // Set remainingTimestep to new calculated deltaT and do the other calcuations
                calculateTimestep();
                updateGrid();
                applyConvection();
                applyExternalForces();
                //applyViscosity();
                calculatePressure();
                applyPressure();
                extrapolateFluidVelocities(); // TODO: Optimize this
                setBoundaryVelocities();

                double remainder = timeElapsed - remainingTimestep;
                remainingTimestep = deltaT;
                
                update(remainder);
            }
            else {
                // Subtract timeElapsed from remainingTimestep
                remainingTimestep -= timeElapsed;
                
                // Advect marker particles by timeElapsed
                moveMarkerParticles(timeElapsed);
            }
        }
};