#include <SDL.h>
#include <vector>
#include <ctime>
#include <iostream>
#include <string>
#include <chrono>

using namespace std;
using namespace chrono;

const int GRID_SIZE = 100;
const int PIXEL_SIZE = 8;
const int WINDOW_SIZE = GRID_SIZE * PIXEL_SIZE;

// Dodaj flagę benchmarku
const bool BENCHMARK_MODE = false;  // true = benchmark, false = wizualizacja
const int BENCHMARK_ITERATIONS = 1000;  // Ile iteracji do pomiaru

struct Versor {
    double x;
    double y;
};

struct cell {
    double in[9];   // 0(not moving) N, NE, E, SE, S, SW, W, NW,
    double out[9];
    double eq[9];
    double ro;
    Versor u;
    bool isWall;
};


Versor c[9] ={
    {0,0},
    {0,1},
    {1,1},
    {1,0},
    {1,-1},
    {0,-1},
    {-1,-1},
    {-1,0},
    {-1,1}
};

double w[9] = {4.0/9.0, 1.0/9.0, 1.0/36.0, 1.0/9.0, 1.0/36.0, 1.0/9.0, 1.0/36.0, 1.0/9.0, 1.0/36.0};


vector<vector<cell>> grid(GRID_SIZE, vector<cell>(GRID_SIZE));
vector<vector<cell>> nextGrid(GRID_SIZE, vector<cell>(GRID_SIZE));

void initialize_grid() {
    srand(time(NULL));

    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            if ((j == 32 && (i < 30 || i > 70)) || i == 0 || i == GRID_SIZE-1 || j == 0 || j == GRID_SIZE-1) {
                grid[i][j].isWall = true;
            }else if (j < 33){
                grid[i][j].ro = 1.0;
                grid[i][j].u = {0.0, 0.0};
                grid[i][j].isWall = false;
            }else {
                grid[i][j].ro = 0.95 + (rand()%5 / 100);
                grid[i][j].u = {0.0, 0.0};
                grid[i][j].isWall = false;
            }
            for (int k = 0; k < 9; k++) {
                //obliczyc eq potem fin = feq reszta zostaje i guess
                grid[i][j].eq[k] = w[k] * grid[i][j].ro * 1.0; //początkowo prędkość zerowa więc wzór uproszczony
                grid[i][j].in[k] = grid[i][j].eq[k];
                grid[i][j].out[k] = grid[i][j].in[k];
            }
        }
    }
}

void kolizja() {
    for (int i = 1; i < GRID_SIZE-1; i++) {
        for (int j = 1; j < GRID_SIZE-1; j++) {
            if (j == 32 && (i < 30 || i > 70)) {
                continue;
            }else {
                //liczenie ro
                double loc_ro = 0.0;
                for (int k = 0; k < 9; k++) {
                    loc_ro += grid[i][j].in[k];
                }
                grid[i][j].ro = loc_ro;


                //liczenie roux i rouy
                double ro_ux = 0.0, ro_uy = 0.0;
                for (int k = 0; k < 9; k++) {
                    ro_ux += grid[i][j].in[k] * c[k].x;
                    ro_uy += grid[i][j].in[k] * c[k].y;
                }

                //liczenie predkosci
                grid[i][j].u = {ro_ux/grid[i][j].ro, ro_uy/grid[i][j].ro};

                for (int k = 0; k < 9; k++) {
                    grid[i][j].eq[k] = w[k] * grid[i][j].ro * (1.0 + 3.0 * (c[k].x *  grid[i][j].u.x + c[k].y *  grid[i][j].u.y) + 4.5 * pow((c[k].x *  grid[i][j].u.x + c[k].y *  grid[i][j].u.y),2) - 1.5 * (grid[i][j].u.x * grid[i][j].u.x + grid[i][j].u.y * grid[i][j].u.y));
                }

                for (int k = 0; k < 9; k++) {
                    grid[i][j].out[k] = grid[i][j].eq[k];
                }
            }
        }
    }
}

void streaming() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            for (int k = 0; k < 4; k++) {
                nextGrid[i][j].in[k] = 0.0;
            }
            nextGrid[i][j].isWall = grid[i][j].isWall;
        }
    }

    for (int i = 1; i < GRID_SIZE-1; i++) {
        for (int j = 1; j < GRID_SIZE-1; j++) {
            if (j == 32 && (i < 30 || i > 70)) continue;

            bool wallUp = (i-1 <= 0) || grid[i-1][j].isWall;
            bool wallDown = (i+1 >= GRID_SIZE-1) || grid[i+1][j].isWall;
            bool wallRight = (j+1 >= GRID_SIZE-1) || grid[i][j+1].isWall;
            bool wallLeft = (j-1 <= 0) || grid[i][j-1].isWall;

            // REST
            nextGrid[i][j].in[0] = grid[i][j].out[0];

            // N
            if (wallUp)
                nextGrid[i][j].in[5] = grid[i][j].out[1];
            else
                nextGrid[i-1][j].in[1] = grid[i][j].out[1];

            // NE
            if (wallUp || wallRight)
                nextGrid[i][j].in[6] = grid[i][j].out[2];
            else
                nextGrid[i-1][j+1].in[2] = grid[i][j].out[2];

            // E
            if (wallRight)
                nextGrid[i][j].in[7] = grid[i][j].out[3];
            else
                nextGrid[i][j+1].in[3] = grid[i][j].out[3];

            // SE
            if (wallDown || wallRight)
                nextGrid[i][j].in[8] = grid[i][j].out[4];
            else
                nextGrid[i+1][j+1].in[4] = grid[i][j].out[4];

            // S
            if (wallDown)
                nextGrid[i][j].in[1] = grid[i][j].out[5];
            else
                nextGrid[i+1][j].in[5] = grid[i][j].out[5];

            // SW
            if (wallDown || wallLeft)
                nextGrid[i][j].in[2] = grid[i][j].out[6];
            else
                nextGrid[i+1][j-1].in[6] = grid[i][j].out[6];

            // W
            if (wallLeft)
                nextGrid[i][j].in[3] = grid[i][j].out[7];
            else
                nextGrid[i][j-1].in[7] = grid[i][j].out[7];

            // NW
            if (wallUp || wallLeft)
                nextGrid[i][j].in[4] = grid[i][j].out[8];
            else
                nextGrid[i-1][j-1].in[8] = grid[i][j].out[8];


        }
    }

    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            for (int k = 0; k < 9; k++) {
                grid[i][j].in[k] = nextGrid[i][j].in[k];
            }
        }
    }
}

void update_simulation() {
    kolizja();
    streaming();
}

void run_benchmark() {
    cout << "\n========== BENCHMARK MODE (CPU) ==========" << endl;
    cout << "Grid size: " << GRID_SIZE << "x" << GRID_SIZE << endl;
    cout << "Iterations: " << BENCHMARK_ITERATIONS << endl;
    cout << "Running..." << endl;

    auto start = high_resolution_clock::now();

    for (int iter = 0; iter < BENCHMARK_ITERATIONS; iter++) {
        update_simulation();
    }

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start);

    cout << "\n========== RESULTS ==========" << endl;
    cout << "Total time: " << duration.count() << " ms" << endl;
    cout << "Time per iteration: " << (double)duration.count() / BENCHMARK_ITERATIONS << " ms" << endl;
    cout << "Iterations per second: " << (BENCHMARK_ITERATIONS * 1000.0) / duration.count() << endl;
    cout << "============================\n" << endl;
}

void setVelocityColor(SDL_Renderer* renderer, double v, double vmax = 0.01) {
    v = std::max(-vmax, std::min(v, vmax));
    int intensity = (int)(255.0 * std::abs(v) / vmax);

    if (v > 0)
        SDL_SetRenderDrawColor(renderer, 255, 255-intensity, 255-intensity, 255);   // czerwony
    else
        SDL_SetRenderDrawColor(renderer, 255-intensity, 255-intensity, 255, 255);   // niebieski
}


int main(int argc, char* argv[]) {
    initialize_grid();

    if (BENCHMARK_MODE) {
        run_benchmark();
        return 0;
    }

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        cout << "SDL init error: " << SDL_GetError() << endl;
        return 1;
    }

    SDL_Window* windowUx = SDL_CreateWindow(
        "LBM velocity Ux",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_SIZE, WINDOW_SIZE, SDL_WINDOW_SHOWN
    );

    SDL_Window* windowUy = SDL_CreateWindow(
        "LBM velocity Uy",
        SDL_WINDOWPOS_CENTERED + WINDOW_SIZE + 10, SDL_WINDOWPOS_CENTERED,
        WINDOW_SIZE, WINDOW_SIZE, SDL_WINDOW_SHOWN
    );

    SDL_Window* windowRo = SDL_CreateWindow(
        "LBM density ro",
        SDL_WINDOWPOS_CENTERED + WINDOW_SIZE + 10, SDL_WINDOWPOS_CENTERED,
        WINDOW_SIZE, WINDOW_SIZE, SDL_WINDOW_SHOWN
    );

    SDL_Renderer* rendererUx = SDL_CreateRenderer(windowUx, -1, SDL_RENDERER_ACCELERATED);
    SDL_Renderer* rendererUy = SDL_CreateRenderer(windowUy, -1, SDL_RENDERER_ACCELERATED);
    SDL_Renderer* rendererRo = SDL_CreateRenderer(windowRo, -1, SDL_RENDERER_ACCELERATED);

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                running = false;
        }

        update_simulation();

        // ===== Ux =====
        SDL_SetRenderDrawColor(rendererUx, 255, 255, 255, 255);
        SDL_RenderClear(rendererUx);

        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                SDL_Rect r{ j * PIXEL_SIZE, i * PIXEL_SIZE, PIXEL_SIZE, PIXEL_SIZE };

                if (grid[i][j].isWall) {
                    SDL_SetRenderDrawColor(rendererUx, 0, 0, 0, 255);
                } else {
                    setVelocityColor(rendererUx, grid[i][j].u.x);
                }

                SDL_RenderFillRect(rendererUx, &r);
            }
        }

        SDL_RenderPresent(rendererUx);

        // ===== Uy =====
        SDL_SetRenderDrawColor(rendererUy, 255, 255, 255, 255);
        SDL_RenderClear(rendererUy);

        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                SDL_Rect r{ j * PIXEL_SIZE, i * PIXEL_SIZE, PIXEL_SIZE, PIXEL_SIZE };

                if (grid[i][j].isWall) {
                    SDL_SetRenderDrawColor(rendererUy, 0, 0, 0, 255);
                } else {
                    setVelocityColor(rendererUy, grid[i][j].u.y);
                }

                SDL_RenderFillRect(rendererUy, &r);
            }
        }

        SDL_RenderPresent(rendererUy);

        // ===== Ro =====
        SDL_SetRenderDrawColor(rendererRo, 255, 255, 255, 255);
        SDL_RenderClear(rendererRo);

        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                SDL_Rect r{ j * PIXEL_SIZE, i * PIXEL_SIZE, PIXEL_SIZE, PIXEL_SIZE };

                if (grid[i][j].isWall) {
                    SDL_SetRenderDrawColor(rendererRo, 0, 0, 0, 255);
                } else {
                    double colorD = (grid[i][j].ro - 0.94) * 100 * (255.0/6.0);
                    auto color = static_cast<uint8_t>(colorD);
                    SDL_SetRenderDrawColor(rendererRo, color, color, 0, 255);
                }

                SDL_RenderFillRect(rendererRo, &r);
            }
        }

        SDL_RenderPresent(rendererRo);

        SDL_Delay(200); // ~60 FPS
    }

    SDL_DestroyRenderer(rendererUx);
    SDL_DestroyRenderer(rendererUy);
    SDL_DestroyRenderer(rendererRo);
    SDL_DestroyWindow(windowUx);
    SDL_DestroyWindow(windowUy);
    SDL_DestroyWindow(windowRo);
    SDL_Quit();

    return 0;
}
