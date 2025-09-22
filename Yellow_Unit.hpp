#ifndef YELLOW_UNIT_H
#define YELLOW_UNIT_H

#define MAX_HEALTH 15  
#define YELLOW_UNIT_IDLE_FRAME 8
#define YELLOW_UNIT_RUN_FRAME 6
#define YELLOW_UNIT_ATTACT 4
#define MAP_WIDTH 3000
#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define YELLOW_UNIT_WIDTH 110
#define YELLOW_UNIT_HEIGHT 110

#define LAND_COORDINATES 28
#define LEVEL2_LAND_COORDINATES 21


bool canTakeDamage = true;
int damageCooldownTimer = 0;

int moveTimer = 0;
float yellowUnitHealth = 15.0f;
int yellowUnitScore = 0;

// Structure for Yellow_Units
typedef struct {
	int idleFrames[YELLOW_UNIT_IDLE_FRAME];
	int runFrames[YELLOW_UNIT_RUN_FRAME];
	int attactFrame[YELLOW_UNIT_ATTACT];

	int currentFrame;
	int frameDelay;
	int frameCounter;

	int x, y;

	int attactFrameIndex;
	int attactFrameDelayer;
	int attactFrameCounter;

	bool isAttacting;
	bool isMoving;
	bool facingRight;

} YellowUnit;

YellowUnit yellowUnit = {
	{ 0 }, { 0 }, { 0 },
	0, 7, 0,
	500, 300,
	0, 3, 0,
	false, false, true
};

// Level 1 collision coordinates
int landX[LAND_COORDINATES] = {
	230, 230, 264, 270, 482, 482, 596,
	596, 635, 635, 751, 751, 940, 940,
	1130, 1124, 1092, 1085, 871, 871,
	796, 796, 676, 676, 638, 638, 341, 340
};
int landY[LAND_COORDINATES] = {
	303, 420, 420, 550, 550, 507, 507,
	470, 470, 426, 426, 463, 463, 549,
	549, 305, 300, 262, 262, 298, 302,
	391, 391, 398, 344, 261, 261, 300
};

// Level 2 collision coordinates
int level2LandX[LEVEL2_LAND_COORDINATES] = {
	136, 136, 1099, 1097, 1015, 1010, 975,
	971, 926, 921, 797, 789, 532, 533,
	397, 394, 336, 335, 305, 136, 136
};
int level2LandY[LEVEL2_LAND_COORDINATES] = {
	457, 632, 632, 409, 408, 434, 436,
	408, 408, 366, 364, 318, 322, 360,
	366, 326, 321, 358, 359, 450, 457
};

void increaseYellowUnitScore() {
	yellowUnitScore++;
}

void Draw_Yellow_Unit_Score() {
	char ch[50];
	sprintf_s(ch, "Score: %d", yellowUnitScore);
	iSetColor(255, 255, 255);
	iText(1151, 610, ch, GLUT_BITMAP_TIMES_ROMAN_24);
}

// collision system for both Level 1 and Level 2
bool Is_Character_On_Land(int x, int y, int currentMap) {
	int centerX = x + YELLOW_UNIT_WIDTH / 2;
	int centerY = y + YELLOW_UNIT_HEIGHT / 2;

	int *landXPtr;
	int *landYPtr;
	int coordsCount;

	if (currentMap == 1) {
		landXPtr = landX;
		landYPtr = landY;
		coordsCount = LAND_COORDINATES;
	}
	else if (currentMap == 2) {
		landXPtr = level2LandX;
		landYPtr = level2LandY;
		coordsCount = LEVEL2_LAND_COORDINATES;
	}
	else {
		return false;
	}

	bool inside = false;
	for (int i = 0, j = coordsCount - 1; i < coordsCount; j = i++) {
		if (((landYPtr[i] > centerY) != (landYPtr[j] > centerY)) &&
			(centerX < (landXPtr[j] - landXPtr[i]) * (centerY - landYPtr[i]) / (landYPtr[j] - landYPtr[i]) + landXPtr[i])) {
			inside = !inside;
		}
	}
	return inside;
}

// Loading the Yellow Unit images
void Load_Yellow_Unit_Images() {
	char path[100];
	for (int i = 0; i < YELLOW_UNIT_IDLE_FRAME; i++) {
		sprintf_s(path, "Character/Yellow_unit/Idle/Idle_%d.png", i + 1);
		yellowUnit.idleFrames[i] = iLoadImage(path);
	}
	for (int i = 0; i < YELLOW_UNIT_RUN_FRAME; i++) {
		sprintf_s(path, "Character/Yellow_unit/Run/Run_%d.png", i + 1);
		yellowUnit.runFrames[i] = iLoadImage(path);
	}
	for (int i = 0; i < YELLOW_UNIT_ATTACT; i++) {
		sprintf_s(path, "Character/Yellow_unit/Attact/Attact_%d.png", i + 1);
		yellowUnit.attactFrame[i] = iLoadImage(path);
	}
}

// Function for updating the frames of Yellow_Units
void Update_Yellow_Unit_Frame() {
	static bool wasMoving = false;

	if (yellowUnit.isAttacting) {
		yellowUnit.attactFrameCounter++;
		if (yellowUnit.attactFrameCounter >= yellowUnit.attactFrameDelayer) {
			yellowUnit.attactFrameIndex++;
			yellowUnit.attactFrameCounter = 0;
			if (yellowUnit.attactFrameIndex >= YELLOW_UNIT_ATTACT) {
				yellowUnit.attactFrameIndex = 0;
				yellowUnit.isAttacting = false;
			}
		}
		return;
	}

	if (wasMoving != yellowUnit.isMoving) {
		yellowUnit.currentFrame = 0;
		yellowUnit.frameCounter = 0;
		wasMoving = yellowUnit.isMoving;
	}

	yellowUnit.frameCounter++;
	if (yellowUnit.frameCounter >= yellowUnit.frameDelay) {
		yellowUnit.frameCounter = 0;
		yellowUnit.currentFrame++;
		int maxFrames = yellowUnit.isMoving ? YELLOW_UNIT_RUN_FRAME : YELLOW_UNIT_IDLE_FRAME;
		if (yellowUnit.currentFrame >= maxFrames)
			yellowUnit.currentFrame = 0;
	}
}

// Function for moving Yellow Unit with polygon boundary collision
void Move_Yellow_Unit(int dx, int dy, int currentMap) {
	int newX = yellowUnit.x + dx;
	int newY = yellowUnit.y + dy;

	if (newX < 0) newX = 0;
	if (newX > SCREEN_WIDTH - YELLOW_UNIT_WIDTH) newX = SCREEN_WIDTH - YELLOW_UNIT_WIDTH;
	if (newY < 0) newY = 0;
	if (newY > SCREEN_HEIGHT - YELLOW_UNIT_HEIGHT) newY = SCREEN_HEIGHT - YELLOW_UNIT_HEIGHT;

	if (Is_Character_On_Land(newX, newY, currentMap)) {
		yellowUnit.x = newX;
		yellowUnit.y = newY;
		yellowUnit.isMoving = true;
		moveTimer = 5;

		if (dx > 0) yellowUnit.facingRight = true;
		else if (dx < 0) yellowUnit.facingRight = false;
	}
}

void Update_Movement_Timer() {
	if (moveTimer > 0) {
		moveTimer--;
		if (moveTimer == 0) yellowUnit.isMoving = false;
	}
}

void Draw_Yellow_Unit() {
	int *currentAnim;
	int frameToDraw;

	if (yellowUnit.isAttacting) {
		currentAnim = yellowUnit.attactFrame;
		frameToDraw = yellowUnit.attactFrameIndex;
	}
	else {
		currentAnim = yellowUnit.isMoving ? yellowUnit.runFrames : yellowUnit.idleFrames;
		frameToDraw = yellowUnit.currentFrame;
	}

	if (yellowUnit.facingRight)
		iShowImage(yellowUnit.x, yellowUnit.y, YELLOW_UNIT_WIDTH, YELLOW_UNIT_HEIGHT, currentAnim[frameToDraw]);
	else
		iShowImage(yellowUnit.x + YELLOW_UNIT_WIDTH, yellowUnit.y, -YELLOW_UNIT_WIDTH, YELLOW_UNIT_HEIGHT, currentAnim[frameToDraw]);
}


void UpdateDamageCooldown() {
	if (!canTakeDamage) {
		damageCooldownTimer--;
		if (damageCooldownTimer <= 0) {
			canTakeDamage = true;   // allow damage again
		}
	}
}
// Function for updating the frames of Yellow_Units
void Draw_Yellow_Unit_Health() {
	int barWidth = 300;
	int barHeight = 20;
	int startX = 20;
	int startY = SCREEN_HEIGHT - 40;

	double healthRatio = (yellowUnitHealth / 15.0);
	iSetColor(255, 0, 0);
	iFilledRectangle(startX, startY, (int)(barWidth * healthRatio), barHeight);

	iSetColor(255, 255, 255);
	iRectangle(startX - 1, startY - 1, barWidth + 2, barHeight + 2);
}

#endif // YELLOW_UNIT_H
