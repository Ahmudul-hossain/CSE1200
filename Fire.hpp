#ifndef FIRE_H
#define FIRE_H

#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#include "Yellow_Unit.hpp"

#define FIRE_IDLE_FRAME 7
#define FIRE_WIDTH 80
#define FIRE_HEIGHT 80
#define MAX_FIRE 10
#define FIRE_DETECT_RADIUS 150
#define MOVE_FREQ_MIN 15  // minimum frames between moves
#define MOVE_FREQ_MAX 25  // maximum frames between moves
#define YELLOW_UNIT_ATTACK_RANGE 10

int fireEnemyCoutLevel1 = 5;
int fireEnemyCountLevel2 = 10;
int fireEnemyCount = fireEnemyCoutLevel1;
// Each enemy has its own move counter, reaction timer, and speed
int moveCounter[MAX_FIRE] = { 0 };
int reactionTimer[MAX_FIRE] = { 0 };
int enemySpeed[MAX_FIRE] = { 0 };
int moveFrequency[MAX_FIRE] = { 0 };
int enemyHealth[MAX_FIRE];
int enemyAttackCooldown[MAX_FIRE] = { 0 }; // Cooldown timer for attack

// Fire enemy structure
typedef struct {
	int idleFrames[FIRE_IDLE_FRAME];
	int currentFrame;
	int frameDelay;
	int frameCounter;
} Fire;

Fire fire = { { 0 }, 0, 5, 0 };

// Spawn positions
int spawnPoints[MAX_FIRE][2] = {
	{ 824, 321 }, { 900, 400 }, { 1000, 500 }, { 850, 450 }, { 950, 300 }
};

// Level 1 Polygon boundary
#define POLY_POINTS 12
double polyX[POLY_POINTS] = { 751, 751, 940, 940, 1130, 1124, 1092, 1085, 871, 871, 796, 796 };
double polyY[POLY_POINTS] = { 426, 463, 463, 549, 549, 305, 300, 262, 262, 298, 302, 391 };

// Level 2 Polygon boundary
#define LEVEL2_POLY_POINTS 21
double level2PolyX[LEVEL2_POLY_POINTS] = {
	136, 136, 1099, 1097, 1015, 1010, 975,
	971, 926, 921, 797, 789, 532, 533,
	397, 394, 336, 335, 305, 136, 136
};
double level2PolyY[LEVEL2_POLY_POINTS] = {
	457, 632, 632, 409, 408, 434, 436,
	408, 408, 366, 364, 318, 322, 360,
	366, 326, 321, 358, 359, 450, 457
};

// Check if inside polygon for both levels
static inline bool IsInsidePolygon(double x, double y, int currentMap) {
	bool c = false;
	double *polyXPtr;
	double *polyYPtr;
	int pointsCount;

	if (currentMap == 1) {
		polyXPtr = polyX;
		polyYPtr = polyY;
		pointsCount = POLY_POINTS;
	}
	else if (currentMap == 2) {
		polyXPtr = level2PolyX;
		polyYPtr = level2PolyY;
		pointsCount = LEVEL2_POLY_POINTS;
	}
	else {
		return false;
	}

	for (int i = 0, j = pointsCount - 1; i < pointsCount; j = i++) {
		if (((polyYPtr[i] > y) != (polyYPtr[j] > y)) &&
			(x < (polyXPtr[j] - polyXPtr[i]) * (y - polyYPtr[i]) / (polyYPtr[j] - polyYPtr[i]) + polyXPtr[i]))
			c = !c;
	}
	return c;
}

// Load fire frames
// Load fire frames and initialize enemies
// Load fire frames and initialize enemies
void Load_Fire(int currentMap) {
	char path[100];

	// Load animation frames
	for (int i = 0; i < FIRE_IDLE_FRAME; i++) {
		sprintf_s(path, "Character/Fire/Idle/Fire_%d.png", i + 1);
		fire.idleFrames[i] = iLoadImage(path);
	}

	srand((unsigned int)time(NULL));

	// Determine number of enemies
	fireEnemyCount = (currentMap == 1) ? fireEnemyCoutLevel1 : fireEnemyCountLevel2;

	const int MIN_DISTANCE = 100;

	for (int i = 0; i < fireEnemyCount; i++) {
		int x, y;
		int attempts = 0;

		while (1) {
			attempts++;
			if (currentMap == 1) {
				// Random within level 1 polygon bounding box
				x = rand() % (940 - 751 + 1) + 751;
				y = rand() % (549 - 262 + 1) + 262;
			}
			else {
				// Random anywhere in screen, check polygon later
				x = rand() % SCREEN_WIDTH;
				y = rand() % SCREEN_HEIGHT;
			}

			// Check polygon for Level 2 or ensure Level 1 point is valid
			if ((currentMap == 2 && !IsInsidePolygon(x, y, 2)) ||
				(currentMap == 1 && !IsInsidePolygon(x, y, 1))) {
				continue;
			}

			// Check distance to all already placed enemies
			bool tooClose = false;
			for (int j = 0; j < i; j++) {
				int dx = x - spawnPoints[j][0];
				int dy = y - spawnPoints[j][1];
				double distance = sqrt((double)dx * dx + dy * dy);
				if (distance < MIN_DISTANCE) {
					tooClose = true;
					break;
				}
			}

			if (!tooClose || attempts > 200) break; // accept if OK or after too many tries
		}

		spawnPoints[i][0] = x;
		spawnPoints[i][1] = y;

		// Initialize per-enemy data
		enemyHealth[i] = 3;
		moveCounter[i] = 0;
		reactionTimer[i] = rand() % 60 + 60;
		moveFrequency[i] = rand() % (MOVE_FREQ_MAX - MOVE_FREQ_MIN + 1) + MOVE_FREQ_MIN;
		enemyAttackCooldown[i] = 0;
		enemySpeed[i] = 1;
	}
}

// Update fire maintaining collision
void Update_Fire_frame() {
	fire.frameCounter++;
	if (fire.frameCounter >= fire.frameDelay) {
		fire.frameCounter = 0;
		fire.currentFrame++;
		if (fire.currentFrame >= FIRE_IDLE_FRAME)
			fire.currentFrame = 0;
	}
}

// Move fire with collision for specific map
// Move fire with collision for specific map
void Move_Fire(int i, int dx, int dy, int currentMap) {
	int newX = spawnPoints[i][0] + dx;
	int newY = spawnPoints[i][1] + dy;

	if (currentMap == 1) {
		// Level 1: restrict movement inside polygon
		if (IsInsidePolygon(newX, newY, currentMap)) {
			spawnPoints[i][0] = newX;
			spawnPoints[i][1] = newY;
		}
	}
	else if (currentMap == 2) {
		// Level 2: allow movement anywhere inside polygon
		if (IsInsidePolygon(newX, newY, currentMap)) {
			spawnPoints[i][0] = newX;
			spawnPoints[i][1] = newY;
		}
		else {
			// If hitting polygon boundary, bounce back
			spawnPoints[i][0] -= dx;
			spawnPoints[i][1] -= dy;
		}
	}
}


// Generate random spawn points inside polygon
void Generate_Level2_SpawnPoints() {
	int count = 0;
	while (count < fireEnemyCountLevel2 && count < MAX_FIRE) {
		int randX = rand() % SCREEN_WIDTH;
		int randY = rand() % SCREEN_HEIGHT;
		if (IsInsidePolygon(randX, randY, 2)) {
			spawnPoints[count][0] = randX;
			spawnPoints[count][1] = randY;

			// Initialize per-enemy data exactly like Load_Fire does
			enemyHealth[count] = 3; // HP
			moveCounter[count] = 0; // movement counter
			reactionTimer[count] = rand() % 60 + 60; // reaction delay
			moveFrequency[count] = rand() % (MOVE_FREQ_MAX - MOVE_FREQ_MIN + 1) + MOVE_FREQ_MIN;
			enemyAttackCooldown[count] = 0;
			enemySpeed[count] = 1;

			count++;
		}
	}
	// Ensure global fireEnemyCount matches the level2 setting
	fireEnemyCount = (fireEnemyCountLevel2 <= MAX_FIRE) ? fireEnemyCountLevel2 : MAX_FIRE;
}

// Move all fire enemies and handle attacks
const int MIN_DISTANCE = 100; // Minimum distance between fire enemies
const int MIN_FOLLOW_DISTANCE = 50;

void Move_All_Fire_Enemies(int currentMap) {
	for (int i = 0; i < fireEnemyCount; i++) {
		if (enemyHealth[i] <= 0) continue;

		moveCounter[i]++;
		if (moveCounter[i] < moveFrequency[i]) continue;
		moveCounter[i] = 0;

		int fx = spawnPoints[i][0];
		int fy = spawnPoints[i][1];

		int dxY = yellowUnit.x + YELLOW_UNIT_WIDTH / 2 - fx;
		int dyY = yellowUnit.y + YELLOW_UNIT_HEIGHT / 2 - fy;
		double distance = sqrt((double)(dxY*dxY + dyY*dyY));

		int dx = 0, dy = 0;

		if (distance <= FIRE_DETECT_RADIUS) {
			if (reactionTimer[i] <= 0) {
				dx = (dxY > 0) ? 1 : (dxY < 0 ? -1 : 0);
				dy = (dyY > 0) ? 1 : (dyY < 0 ? -1 : 0);

				if (distance < 50 && enemyAttackCooldown[i] <= 0) {
					if (yellowUnitHealth > 0 && canTakeDamage) {
						yellowUnitHealth--;
						canTakeDamage = false;
						damageCooldownTimer = 20;
					}
					enemyAttackCooldown[i] = 60;
				}
			}
			else {
				reactionTimer[i]--;
				dx = (rand() % 3) - 1;
				dy = (rand() % 3) - 1;
			}
		}
		else {
			dx = (rand() % 3) - 1;
			dy = (rand() % 3) - 1;
			reactionTimer[i] = rand() % 60 + 60;
		}

		dx *= enemySpeed[i];
		dy *= enemySpeed[i];

		// --- Separation logic: push enemies apart if too close ---
		for (int j = 0; j < fireEnemyCount; j++) {
			if (i == j || enemyHealth[j] <= 0) continue;
			int otherX = spawnPoints[j][0];
			int otherY = spawnPoints[j][1];
			int diffX = fx + dx - otherX;
			int diffY = fy + dy - otherY;
			double dist = sqrt((double)(diffX*diffX + diffY*diffY));
			if (dist < MIN_FOLLOW_DISTANCE && dist > 0) {
				double pushFactor = (MIN_FOLLOW_DISTANCE - dist) / dist * 0.5;
				dx += (int)(diffX * pushFactor);
				dy += (int)(diffY * pushFactor);
			}
		}

		Move_Fire(i, dx, dy, currentMap);

		if (enemyAttackCooldown[i] > 0) enemyAttackCooldown[i]--;
	}
}

// Draw fire enemies
void Draw_Fire() {
	for (int i = 0; i < fireEnemyCount; i++) {  // FIXED: Use fireEnemyCount instead of MAX_FIRE
		if (enemyHealth[i] <= 0) continue; // Skip dead enemies

		int centerX = spawnPoints[i][0] - FIRE_WIDTH / 2;
		int centerY = spawnPoints[i][1] - FIRE_HEIGHT / 2;
		iShowImage(centerX, centerY, FIRE_WIDTH, FIRE_HEIGHT, fire.idleFrames[fire.currentFrame]);
	}
}

// Check if Yellow Unit attack hits any Fire enemy
// Check if Yellow Unit attack hits any Fire enemy
void Check_YellowUnit_Attack() {
	int attackRangeX = YELLOW_UNIT_ATTACK_RANGE;
	int attackRangeY = YELLOW_UNIT_ATTACK_RANGE;

	// Place hitbox in front of Yellow Unit
	int attackX = yellowUnit.facingRight ?
		yellowUnit.x + YELLOW_UNIT_WIDTH :
		yellowUnit.x - attackRangeX;

	// Center the hitbox vertically
	int attackY = yellowUnit.y + (YELLOW_UNIT_HEIGHT * 2 / 3) - attackRangeY / 2;

	// Only allow one enemy to be hit per attack frame
	for (int i = 0; i < fireEnemyCount; i++) {
		if (enemyHealth[i] <= 0) continue; // skip dead enemies

		int enemyX = spawnPoints[i][0];
		int enemyY = spawnPoints[i][1];

		// Rectangular collision check
		if (enemyX + FIRE_WIDTH > attackX && enemyX < attackX + attackRangeX &&
			enemyY + FIRE_HEIGHT > attackY && enemyY < attackY + attackRangeY) {

			// Enemy is hit, reduce health
			enemyHealth[i]--;

			if (enemyHealth[i] <= 0) {
				enemyHealth[i] = 0;
				increaseYellowUnitScore();
			}

			break; // Stop after hitting the first enemy
		}
	}
}



#endif