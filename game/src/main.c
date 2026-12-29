#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "raymath.h"

#define RAY_RANGE 200
#define POP_SIZE 200
#define SPAWNPOINTX 110
#define SPAWNPOINTY 433
#define BRAIN_FILE_PATH "resources/brains.bin"
#define CHECKPOINT_COUNT 7
#define CHECKPOINT_RADIUS 75
#define MAX_CHECKPOINT_TIME 600
#define CHECKPOINT_REWARD 1000

typedef struct GameObject GameObject;

// transform structure
typedef struct {
    Vector2 x;
    Vector2 y;
    Vector2 position;
    Vector2 size;
    float rotation;
} Transform2D;

// CarProperties structure managing both constant and dynamic variables of the car
typedef struct {
    float maxSpeed;
    float speed;
    float acceleration;
    float wheelbase;
    float steerRad;
    float brakeFactor;
    bool collision;
} CarProperties;

// Brain structure (neural network) of the car
typedef struct {
    float w1[6][8];
    float b1[6];
    float w2[2][6];
    float b2[2];
} Brain;

// Structure that holds checkpoint information
typedef struct {
    int collectedCheckpoints;
    int framesAlive;
    int frameCounter;
    Vector2 checkPointsPos[CHECKPOINT_COUNT];
} CheckPointManager;

// GameObject structure used for any type of objects, mostly the cars 
struct GameObject {
    int id;
    Transform2D transform;
    GameObject *parent;
    GameObject *firstChild;
    GameObject *nextSibling;
    CarProperties carProperties;
    Brain brain;
    float fitness;
    float rayRanges[7];
    CheckPointManager checkPointManager;
};

// track information
typedef struct {
    Image img;
    Color obstacleColor;
} Track;


void addChild(GameObject* obj, GameObject* child);
Vector2 getWorldPos(GameObject* obj);
float sendRay(GameObject* car, Track* track, int maxRange, float angle);
void sendAllRays(GameObject* car, Track* track);
bool collision(GameObject* car, Track* track);
void begin(GameObject* car, Vector2 spawnPoint);
void freeze(GameObject* car);
void gas(GameObject* car);
void reverse(GameObject* car);
void friction(GameObject* car);
void steerLeft(GameObject* car);
void steerRight(GameObject* car);
void autoDrive(GameObject* car);
void allocCars(GameObject* carList[], GameObject* parent);
void randomWeights(GameObject* carList[]);
void freePopulation(GameObject* carList[]);
void driveAi(GameObject* car);
float rand01(void);
float randRange(float min, float max);
void saveBrain(GameObject* car, FILE* brainFile);
void saveAllBrains(GameObject* carList[]);
void loadAllBrains(GameObject* carList[]);
void manageCheckpoints(GameObject* car);

int main(void)
{
    float windowWidth = 1400;
    float windowHeight = 1000;
    InitWindow(windowWidth, windowHeight, "Car game");
    SetTargetFPS(60);

    Vector2 checkPointsPos[CHECKPOINT_COUNT] = {
        {435, 152},
        {888, 203},
        {1238, 253},
        {1145, 716},
        {827, 677},
        {487, 720},
        {181, 598}
    };

    // car texture (400x193)
    Texture2D carTex = LoadTexture("resources/car_yellow.png");

    // track texture (1400x1000)
    Texture2D trackTex = LoadTexture("resources/track_01.png");

    GameObject* carList[POP_SIZE];

    GameObject population = {0};

    Track track = {
        .img = LoadImage("resources/track_01.png"),
        .obstacleColor = (Color){127, 127, 127, 255}
    };

    bool simulationPaused = false;

    allocCars(carList, &population);
    randomWeights(carList);

    //saveAllBrains(carList);
    //loadAllBrains(carList);

    while (!WindowShouldClose())
    {
        
        // prints the current state of all car's fitnesses
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            for(int i = 0; i < POP_SIZE; i++){
                printf("%.0f ", carList[i]->fitness);
            }
        }

        // pauses JUST the movement of the cars
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            simulationPaused = !simulationPaused;
        }

        // load brains
        if(IsKeyPressed(KEY_Q)){
            loadAllBrains(carList);
        }

        // drives all alive cars
        if(GetFrameTime() < 0.05 && !simulationPaused){
            for(int i = 0; i < POP_SIZE; i++){
                if(carList[i]->carProperties.collision == false){
                    driveAi(carList[i]);
                    manageCheckpoints(carList[i]);
                }
            }
        }
        

        // actual position changes
        if(GetFrameTime() < 0.05 && !simulationPaused){
            for(int i = 0; i < POP_SIZE; i++){
                
                //skips already collided cars
                if(carList[i]->carProperties.collision == true){
                    continue;
                }
                
                // car movement
                carList[i]->transform.position = Vector2Add(carList[i]->transform.position, Vector2Scale(carList[i]->transform.x, carList[i]->carProperties.speed*GetFrameTime()));

                // car rotation
                carList[i]->transform.x = Vector2Rotate((Vector2){ 1, 0 }, carList[i]->transform.rotation * DEG2RAD);
                carList[i]->transform.y = Vector2Rotate((Vector2){ 0, 1 }, carList[i]->transform.rotation * DEG2RAD);
            }
        }

        // freezing collided cars
        for(int i = 0; i < POP_SIZE; i++){
            if(!carList[i]->carProperties.collision && collision(carList[i], &track)){
                carList[i]->carProperties.collision = true;
                freeze(carList[i]);
            }
        }
        
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawTexturePro(trackTex, 
            (Rectangle){ 0, 0, windowWidth, windowHeight},
            (Rectangle){ 0, 0, windowWidth, windowHeight},
            (Vector2){0, 0},
        0.0f, WHITE);

        // ray computation (only for alive cars)
        for(int i = 0; i < POP_SIZE; i++){
            if(!carList[i]->carProperties.collision){
                sendAllRays(carList[i], &track);
            }
        }

        // car rendering
        for(int i = 0; i < POP_SIZE; i++){
            DrawTexturePro(carTex, 
                (Rectangle){ 0, 0, (float)carTex.width, (float)carTex.height },
                (Rectangle){carList[i]->transform.position.x, carList[i]->transform.position.y, carList[i]->transform.size.x, carList[i]->transform.size.y},
                (Vector2){ carList[i]->transform.size.x / 2, carList[i]->transform.size.y / 2 }, 
                carList[i]->transform.rotation,
            WHITE);
        }

        // checkpoint rendering
        for(int i = 0; i < CHECKPOINT_COUNT; i++){
            DrawCircleLines(checkPointsPos[i].x, checkPointsPos[i].y, CHECKPOINT_RADIUS, PINK);
        }
        

        EndDrawing();
    }

    UnloadTexture(trackTex);
    UnloadTexture(carTex);
    UnloadImage(track.img);
    freePopulation(carList);
    CloseWindow();
    return 0;
    
}

// adds another child object to the object and links it to the last child
void addChild(GameObject* obj, GameObject* child){

    child->parent = obj;

    GameObject* active = obj->firstChild;

    if(active == NULL){
        obj->firstChild = child;
        return;
    }

    while(active->nextSibling != NULL){
        active = active->nextSibling;
    }

    active->nextSibling = child;
    return;
}

// walks through all parent objects and calculates world coordinates from basis vectors
Vector2 getWorldPos(GameObject* obj){

    GameObject* active = obj;
    Vector2 position = active->transform.position;

    while(active->parent != NULL){
        GameObject* p = active->parent;

        position = (Vector2){
            p->transform.position.x + position.x * p->transform.x.x + position.y * p->transform.y.x, 
            p->transform.position.y + position.y * p->transform.y.y + position.x * p->transform.x.y
        };
        active = active->parent;
    }
    return position;
}

// sends a single ray from the car and returns the distance to closest wall in that direction
float sendRay(GameObject* car, Track* track, int maxRange, float angle){
    Vector2 baseVectorX = Vector2Rotate(car->transform.x, angle * DEG2RAD);
    baseVectorX = Vector2Normalize(baseVectorX);
    Vector2 point = car->transform.position;
    //Vector2 lastPoint = car->transform.position;

    for(int i = 0; i < maxRange; i++){
        point = Vector2Add(point, baseVectorX);

        if(point.x >= 1400 || point.x < 0 || point.y >= 1000 || point.y < 0){
            //DrawLine(car->transform.position.x, car->transform.position.y, lastPoint.x, lastPoint.y, RED);
            return i;
        }

        Color c = GetImageColor(track->img, (int)point.x, (int)point.y);
        Color oColor = track->obstacleColor;

        if(c.r == oColor.r && c.g == oColor.g && c.b == oColor.b){
            //DrawLine(car->transform.position.x, car->transform.position.y, lastPoint.x, lastPoint.y, RED);
            return i;
        }

        //lastPoint = point;
    }

    //DrawLine(car->transform.position.x, car->transform.position.y, lastPoint.x, lastPoint.y, VIOLET);
    return maxRange;
}

// sends all 7 rays in all directions (-90° to 90°)
void sendAllRays(GameObject* car, Track* track){
    for(int i = 0; i < 7; i ++){
        car->rayRanges[i] = sendRay(car, track, RAY_RANGE, 90 - i*30);
    }
}

bool collision(GameObject* car, Track* track){
    // half width, half height
    float hw = car->transform.size.x/2;
    float hh = car->transform.size.y/2;

    // window width, window height
    float ww = 1400;
    float wh = 1000;

    Vector2 fwd  = Vector2Scale(car->transform.x, hw); // center to front
    Vector2 side = Vector2Scale(car->transform.y, hh); // center to side

    Vector2 corners[4] = {
        Vector2Add(car->transform.position, Vector2Subtract(fwd, side)), // front left
        Vector2Add(car->transform.position, Vector2Add(fwd, side)),      // front right
        Vector2Subtract(car->transform.position, Vector2Subtract(fwd, side)), // back right
        Vector2Subtract(car->transform.position, Vector2Add(fwd, side))  // back left
    };

    for(int i = 0; i < 4; i++){
        if(corners[i].x >= ww || corners[i].x < 0 || corners[i].y >= wh || corners[i].y < 0){
            return true;   
        }
        Color c = GetImageColor(track->img, (int)corners[i].x, (int)corners[i].y);
        if(c.r == track->obstacleColor.r && c.g == track->obstacleColor.g && c.b == track->obstacleColor.b){
            return true;
        }
    }
    return false;
}

// sets a car to a starting position and resets its variables
void begin(GameObject* car, Vector2 spawnPoint){
    car->transform.position = spawnPoint;
    car->transform.rotation = -90;
    car->carProperties.speed = 0;
    car->carProperties.collision = false;
    car->transform.x = Vector2Rotate((Vector2){ 1, 0 }, -90*DEG2RAD);
    car->transform.y = Vector2Rotate((Vector2){ 0, 1 }, -90*DEG2RAD);
    car->fitness = 0.0f;
    car->checkPointManager.collectedCheckpoints = 0;
    car->checkPointManager.framesAlive = 0;
    car->checkPointManager.frameCounter = 0;
}

// freezes the movement
void freeze(GameObject* car){
    car->carProperties.speed = 0;
}

// forward movement 
void gas(GameObject* car){

    car->carProperties.speed += car->carProperties.acceleration * GetFrameTime();

    if(car->carProperties.speed > car->carProperties.maxSpeed){
        car->carProperties.speed = car->carProperties.maxSpeed;
    }
}

// brake & backward movement
void reverse(GameObject* car){
    if(car->carProperties.speed > 0){
        car->carProperties.speed -= car->carProperties.acceleration * GetFrameTime() * car->carProperties.brakeFactor;
    }
    else{
        car->carProperties.speed -= car->carProperties.acceleration * GetFrameTime() * 0.85;
    }
    if(car->carProperties.speed < -car->carProperties.maxSpeed*0.85){
        car->carProperties.speed = -car->carProperties.maxSpeed*0.85;
    }
}

// slows car due to friction
void friction(GameObject* car){
    if(car->carProperties.speed > 50){
        car->carProperties.speed *= 0.98; 
    }
    else if(car->carProperties.speed <= 50){
        car->carProperties.speed *= 0.95; 
    }
}

// steers to the left
void steerLeft(GameObject* car){
    float angularVel = (car->carProperties.speed / car->carProperties.wheelbase) * tanf(car->carProperties.steerRad) * RAD2DEG;

    car->transform.rotation -= angularVel * GetFrameTime();
}

// steers to the right
void steerRight(GameObject* car){
    float angularVel = (car->carProperties.speed / car->carProperties.wheelbase) * tanf(car->carProperties.steerRad) * RAD2DEG;

    car->transform.rotation += angularVel * GetFrameTime();
}

// custom set of instructions able to pass a lap in the current track
void autoDrive(GameObject* car){
    float *sensors = car->rayRanges;

    if(sensors[3] < 180 || sensors[2] < 100 || sensors[4] < 100){
        if(sensors[2] < sensors[4]){
            steerLeft(car);
        }
        else if(sensors[2] > sensors[4]){
            steerRight(car);
        }
    }
    
    
    gas(car);
}

// allocates memory for the cars, links them as children of an empty GameObject, and initializes default values
void allocCars(GameObject* carList[], GameObject* parent){
    for(int i = 0; i < POP_SIZE; i++){
        GameObject* car = malloc(sizeof(GameObject));
        
        if(car == NULL){
            return;
        }

        *car = (GameObject){
            .id = i,
            .transform = {
                .x        = { 1, 0 },
                .y        = { 0, 1 },
                .position = { 200, 300 },
                .size     = { 100, 48 },
                .rotation = 0.0f
            },
            .carProperties = {
                .maxSpeed     = 300.0f,
                .acceleration = 300.0f,
                .wheelbase    = 100.0f / 1.5f,
                .steerRad     = 30.0f * DEG2RAD,
                .brakeFactor  = 1.5f
            },

            .checkPointManager = {
                .checkPointsPos = {
                    {435, 152},
                    {888, 203},
                    {1238, 253},
                    {1145, 716},
                    {827, 677},
                    {487, 720},
                    {181, 598}
                }
            }
            
        };
        addChild(parent, car);
        carList[i] = car;
        begin(car, (Vector2){SPAWNPOINTX, SPAWNPOINTY});
    }
}

// initializes random weights and biases in each car's neural network
void randomWeights(GameObject* carList[]){
    for(int k = 0; k < POP_SIZE; k++){
        GameObject* car = carList[k];

        for(int i = 0; i < 6; i++){
            for(int j = 0; j < 8; j++){
                car->brain.w1[i][j] = randRange(-1, 1);
            }
        }

        for(int i = 0; i < 2; i++){
            for(int j = 0; j < 6; j++){
                car->brain.w2[i][j] = randRange(-1, 1);
            }
        }

        for(int i = 0; i < 6; i++){
            car->brain.b1[i] = randRange(-1, 1);
        }

        for(int i = 0; i < 2; i++){
            car->brain.b2[i] = randRange(-1, 1);
        }
    }
}

// frees memory of all cars
void freePopulation(GameObject* carList[]){
    for(int i = 0; i < POP_SIZE; i++){
        free(carList[i]);
    }
}

// custom instructions to drive a car based on their neural network
void driveAi(GameObject* car){

    float hidden[6];
    float inputs[8];

    for(int i = 0; i < 7; i++){
        inputs[i] = car->rayRanges[i]/RAY_RANGE;
    }

    inputs[7] = car->carProperties.speed/car->carProperties.maxSpeed;

    for(int i = 0; i < 6; i++){ 

        float sum = car->brain.b1[i];
        
        for(int j = 0; j < 8; j++){
            sum += car->brain.w1[i][j] * inputs[j];
        }

        hidden[i] = tanhf(sum);
    }

    float out[2];

    for(int i = 0; i < 2; i++){
        float sum = car->brain.b2[i];

        for(int j = 0; j < 6; j++){
            sum += car->brain.w2[i][j] * hidden[j];
        }

        out[i] = tanhf(sum);
    }

    // steering
    if(out[0] > 0.2){
        steerRight(car);
    }
    if(out[0] < -0.2){
        steerLeft(car);
    }

    // gas/brake
    if(out[1] > 0.2){
        gas(car);
    }
    else if(out[1] < -0.2){
        reverse(car);
    }
    else{
        friction(car);
    }

    return;
}

// random float number 0 to 1
float rand01(void) {
    return GetRandomValue(0, 10000) / 10000.0f;
}

// random float number min to max
float randRange(float min, float max) {
    return min + rand01() * (max - min);
}

// saves all the brain structures to a binary brainFile
void saveBrain(GameObject* car, FILE* brainFile){
    fwrite(&(car->brain), sizeof(Brain), 1, brainFile);
}

// saves all brains in a current run
void saveAllBrains(GameObject* carList[]){
    FILE* brainFile = fopen(BRAIN_FILE_PATH, "wb");
    int pop_size = POP_SIZE;

    if(brainFile == NULL){
        fprintf(stderr, "Couldn't open brainFile\n");
        return;
    }

    fwrite(&pop_size, sizeof(int), 1, brainFile);

    for(int i = 0; i < POP_SIZE; i++){
        saveBrain(carList[i], brainFile);
    }

    fclose(brainFile);
    printf("Brains saved\n");
}

// loads all saved brains from the binary file if the population size matches
void loadAllBrains(GameObject* carList[]){
    FILE* brainFile = fopen(BRAIN_FILE_PATH, "rb");
    int pop_size;

    if(brainFile == NULL){
        fprintf(stderr, "Couldn't open brainFile\n");
        return;
    }

    fread(&pop_size, sizeof(int), 1, brainFile);
    if(pop_size != POP_SIZE){
        fprintf(stderr, "Unable to load brain due to different size of population\n");
        fclose(brainFile);
        return;
    }

    for(int i = 0; i < POP_SIZE; i++){
        fread(&(carList[i]->brain), sizeof(Brain), 1, brainFile);
    }

    fclose(brainFile);
    printf("Brains loaded\n");
}

// manages fitness score and checkpoint progress of each car
void manageCheckpoints(GameObject* car){
    // custom elimination rules
    if(car->checkPointManager.frameCounter >= MAX_CHECKPOINT_TIME){
        car->carProperties.collision = true;
        freeze(car);
        return;
    }
    car->checkPointManager.frameCounter ++;
    car->checkPointManager.framesAlive ++;
    car->fitness += 0.1f;
    
    Vector2 target = car->checkPointManager.checkPointsPos[car->checkPointManager.collectedCheckpoints % CHECKPOINT_COUNT];

    // car <-> checkpoint collision detection
    if(Vector2Distance(car->transform.position, target) <= CHECKPOINT_RADIUS){
        car->checkPointManager.collectedCheckpoints ++;
        car->fitness += CHECKPOINT_REWARD - 1*car->checkPointManager.frameCounter;
        car->checkPointManager.frameCounter = 0;
    }
}