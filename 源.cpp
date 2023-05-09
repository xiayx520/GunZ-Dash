//1.实现游戏背景
//2.实现玩家奔跑
//3.实现玩家跳跃
//4.实现小乌龟随机出现
//5.封装障碍物
//6.实现玩家下蹲
//7.实现碰撞
//8.添加音效，添加血条
//9.判断游戏结束
//10.计分系统，显示分数
//11.判断游戏胜利
#define _CRT_SECURE_NO_WARNINGS
#include<stdio.h>
#include<easyx.h>
#include<conio.h>
#include<vector>
#include "tools.h"
#define WIN_WIDTH 1012
#define WIN_HEIGHT 396
#define SPEED 6
#define OBSTACLE_COUNT 10
#define WIN_SCOER 50
using namespace std;
//背景图片
IMAGE imgBgs[3];
int bgX[3];//背景X坐标
int bgSpeed[3] = { 1,2,4 };
//玩家奔跑
IMAGE imgHeros[12];
int heroX;//玩家X坐标
int heroY;//玩家Y坐标
int heroIndex;
bool heroJump;//玩家跳跃状态
int jumpHeightMax;
int heroJumpOff;
int update;//刷新画面
typedef enum
{
	TORTOISE,//乌龟0
	LION,//狮子1
	HOOK1,
	HOOK2,
	HOOK3,
	HOOK4,
	OBSTACALE_TYPE_COUNT//6
}obstacle_type;
vector<vector<IMAGE>>obstacleImgs;//存放所有障碍物图片
typedef struct obstacle
{
	int type;
	int imgIndex;//当前显示图片序号
	int x, y;
	int speed;
	int power;//伤害
	bool exist;
	bool hited;
	bool passed;
}obstacle_t;
obstacle_t obstacles[OBSTACLE_COUNT];
int lastObsIndex;
IMAGE imgheroDown[2];
bool heroDown;
int heroBlood;
int score;
IMAGE imgSZ[10];
void init()
{
	//创建游戏窗口
	initgraph(WIN_WIDTH, WIN_HEIGHT);
	//加载背景资源
	char name[64];
	for (int i = 0; i < 3; i++)
	{
		sprintf(name, "res/bg%03d.png", i + 1);
		loadimage(&imgBgs[i], name);
		bgX[i] = 0;
	}
	//加载玩家奔跑资源
	for (int i = 0; i < 12; i++)
	{
		sprintf(name, "res/hero%d.png", i + 1);
		loadimage(&imgHeros[i], name);
	}
	//玩家初始位置
	heroX = WIN_WIDTH * 0.5 - imgHeros[0].getwidth() * 0.5;
	heroY = WIN_HEIGHT - imgHeros[0].getheight() - 35;
	heroIndex = 0;
	heroJump = false;
	jumpHeightMax = WIN_HEIGHT - imgHeros[0].getheight() - 165;
	heroJumpOff = -SPEED;
	update = true;
	IMAGE imgTort;
	loadimage(&imgTort, "res/t1.png");
	vector<IMAGE>imgTortArray;
	imgTortArray.push_back(imgTort);
	obstacleImgs.push_back(imgTortArray);

	IMAGE imgLion;
	vector<IMAGE>imgLionArray;
	for (int i = 0; i < 6; i++)
	{
		sprintf(name, "res/p%d.png", i + 1);
		loadimage(&imgLion, name);
		imgLionArray.push_back(imgLion);
	}
	obstacleImgs.push_back(imgLionArray);
	//初始化障碍物池
	for (int i = 0; i < OBSTACLE_COUNT; i++)
	{
		obstacles[i].exist = false;
	}
	//加载下蹲素材
	loadimage(&imgheroDown[0], "res/d1.png");
	loadimage(&imgheroDown[1], "res/d2.png");
	heroDown = false;
	//加载柱子图片
	IMAGE imgH;
	for (int i = 0; i < 4; i++)
	{
		vector<IMAGE>imgHookArray;
		sprintf(name, "res/h%d.png", i + 1);
		loadimage(&imgH, name, 63, 260, true);
		imgHookArray.push_back(imgH);
		obstacleImgs.push_back(imgHookArray);
	}
	heroBlood = 100;
	//预加载音效
	preLoadSound("res/hit.mp3");
	mciSendString("play res/bg.mp3 repeat", 0, 0, 0);
	lastObsIndex = -1;
	score = 0;
	//加载数字图片
	for (int i = 0; i < 10; i++)
	{
		sprintf(name, "res/sz/%d.png", i);
		loadimage(&imgSZ[i], name);
	}
}
void createObstacle()
{
	int i;
	for (i = 0; i < OBSTACLE_COUNT; i++)
	{
		if (obstacles[i].exist == false)
		{
			break;
		}
	}
	if (i >= OBSTACLE_COUNT)
	{
		return;
	}
	obstacles[i].exist = true;
	obstacles[i].hited = false;
	obstacles[i].imgIndex = 0;
	//obstacles[i].type = (obstacle_type)(rand() % OBSTACALE_TYPE_COUNT);
	obstacles[i].type = (obstacle_type)(rand() % 3);
	if (lastObsIndex >= 0 &&
		obstacles[lastObsIndex].type >= HOOK1 &&
		obstacles[lastObsIndex].type <= HOOK4 &&
		obstacles[i].type == LION &&
		obstacles[lastObsIndex].x > (WIN_WIDTH - 500))
	{
		obstacles[i].type = TORTOISE;
	}
	lastObsIndex = i;
	if (obstacles[i].type == HOOK1)
	{
		obstacles[i].type += rand() % 4;
	}
	obstacles[i].x = WIN_WIDTH;
	obstacles[i].y = 360 - obstacleImgs[obstacles[i].type][0].getheight();
	if (obstacles[i].type == TORTOISE)
	{
		obstacles[i].speed = 0;
		obstacles[i].power = 5;
	}
	else if (obstacles[i].type == LION)
	{
		obstacles[i].speed = 5;
		obstacles[i].power = 20;
	}
	else if (obstacles[i].type >= HOOK1 && obstacles[i].type <= HOOK4)
	{
		obstacles[i].speed = 0;
		obstacles[i].power = 10;
		obstacles[i].y = 0;
	}
	obstacles[i].passed = false;
}
void checkHit()
{
	for (int i = 0; i < OBSTACLE_COUNT; i++)
	{
		if (obstacles[i].exist && !obstacles[i].hited)
		{
			int a1x, a1y, a2x, a2y;
			int off = 30;
			if (!heroDown)
			{
				a1x = heroX + off;
				a1y = heroY + off;
				a2x = heroX + imgHeros[heroIndex].getwidth() - off;
				a2y = heroY + imgHeros[heroIndex].getheight();
			}
			else
			{
				a1x = heroX + off;
				a1y = 360 - imgheroDown[heroIndex].getheight();
				a2x = heroX + imgheroDown[heroIndex].getwidth() - off;
				a2y = 360;
			}
			int b1x = obstacles[i].x + off;
			int b1y = obstacles[i].y + off;
			int b2x = obstacles[i].x
				+ obstacleImgs[obstacles[i].type][obstacles[i].imgIndex].getwidth() - off;
			int b2y = obstacles[i].y
				+ obstacleImgs[obstacles[i].type][obstacles[i].imgIndex].getheight();
			if (rectIntersect(a1x, a1y, a2x, a2y, b1x, b1y, b2x, b2y))
			{
				heroBlood -= obstacles[i].power;
				printf("血量%d\n", heroBlood);
				playSound("res/hit.mp3");
				obstacles[i].hited = true;
			}
		}
	}
}
void fly()
{
	for (int i = 0; i < 3; i++)
	{
		bgX[i] -= bgSpeed[i];
		if (bgX[i] < -WIN_WIDTH)
		{
			bgX[i] = 0;
		}
	}
	//实现跳跃
	if (heroJump)
	{
		if (heroY < jumpHeightMax)
		{
			heroJumpOff = SPEED;
		}
		heroY += heroJumpOff;
		if (heroY > WIN_HEIGHT - imgHeros[0].getheight() - 35)
		{
			heroJump = false;
			heroJumpOff = -SPEED;
		}
	}
	else if (heroDown)
	{
		static int count = 0;
		int delays[2] = { 8,30 };
		count++;
		if (count > delays[heroIndex])
		{
			count = 0;
			heroIndex++;
			if (heroIndex >= 2)
			{
				heroIndex = 0;
				heroDown = false;
			}
		}
	}
	else//不跳跃
	{
		heroIndex = (heroIndex + 1) % 12;
	}
	//创建小乌龟
	static int frameCount = 0;
	static int enemyFre = 50;
	frameCount++;
	if (frameCount > enemyFre)
	{
		frameCount = 0;
		enemyFre = 50 + rand() % 51;
		createObstacle();
	}
	//更新障碍物坐标
	for (int i = 0; i < OBSTACLE_COUNT; i++)
	{
		if (obstacles[i].exist)
		{
			obstacles[i].x -= obstacles[i].speed + bgSpeed[2];
			if (obstacles[i].x < -obstacleImgs[obstacles[i].type][0].getwidth() * 2)
			{
				obstacles[i].exist = false;
			}
			int len = obstacleImgs[obstacles[i].type].size();
			obstacles[i].imgIndex = (obstacles[i].imgIndex + 1) % len;
		}
	}
	//碰撞检测
	checkHit();
}
//渲染游戏背景(a.3重，b.循环滚动)
void updateBg()
{
	putimagePNG2(bgX[0], 0, &imgBgs[0]);
	putimagePNG2(bgX[1], 119, &imgBgs[1]);
	putimagePNG2(bgX[2], 330, &imgBgs[2]);
}
void jump()
{
	heroJump = true;
	update = true;
}
void down()
{
	heroDown = true;
	update = true;
	heroIndex = 0;
}
void keyEvent()
{
	char ch;
	if (_kbhit())
	{
		ch = _getch();
		if (ch == ' ')
		{
			jump();
		}
		else if (ch == 's')
		{
			down();
		}
	}
}
void updateEnemy()
{
	for (int i = 0; i < OBSTACLE_COUNT; i++)
	{
		if (obstacles[i].exist)
		{
			putimagePNG2(obstacles[i].x, obstacles[i].y, WIN_WIDTH,
				&obstacleImgs[obstacles[i].type][obstacles[i].imgIndex]);
		}
	}
}
void updateHero()
{
	if (!heroDown)
	{
		putimagePNG2(heroX, heroY, &imgHeros[heroIndex]);
	}
	else
	{
		int y = 360 - imgheroDown[heroIndex].getheight();
		putimagePNG2(heroX, y, &imgheroDown[heroIndex]);
	}
}
void updateBloodBar()
{
	drawBloodBar(10, 10, 200, 10, 2, BLUE, DARKGRAY, RED, heroBlood / 100.0);
}
void checkOver()
{
	if (heroBlood <= 0)
	{
		loadimage(0, "res/over.png");
		FlushBatchDraw();
		mciSendString("stop res/bg.mp3", 0, 0, 0);
		system("pause");
		heroBlood = 100;
		score = 0;
		mciSendString("play res/bg.mp3 repeat", 0, 0, 0);
	}
}
void checkScore()
{
	for (int i = 0; i < OBSTACLE_COUNT; i++)
	{
		if (obstacles[i].exist &&
			!obstacles[i].passed &&
			!obstacles[i].hited &&
			obstacles[i].x + obstacleImgs[obstacles[i].type][0].getwidth() < heroX)
		{
			score++;
			obstacles[i].passed = true;
			printf("score:%d\n", score);
		}
	}
}
void updateScore()
{
	char str[8];
	sprintf(str, "%d", score);
	int x = 20;
	int y = 25;
	for (int i = 0; str[i]; i++)
	{
		int sz = str[i] - '0';
		putimagePNG(x, y, &imgSZ[sz]);
		x += imgSZ[sz].getwidth() + 5;
	}
}
void checkWin()
{
	if (score >= WIN_SCOER)
	{
		FlushBatchDraw();
		mciSendString("play res/win.mp3", 0, 0, 0);
		Sleep(3000);
		loadimage(0, "res/win.png");
		FlushBatchDraw();
		mciSendString("stop res/bg.mp3", 0, 0, 0);
		system("pause");
		//下一局
		heroBlood = 100;
		score = 0;
		mciSendString("play res/bg.mp3 repeat", 0, 0, 0);
	}
}
int main()
{
	init();
	loadimage(0, "res/over.png");
	system("pause");
	int timer = 0;
	while (1)
	{
		keyEvent();
		timer += getDelay();
		if (timer > 30)
		{
			timer = 0;
			update = true;
		}
		if (update)
		{
			update = false;
			BeginBatchDraw();
			updateBg();
			//putimagePNG2(heroX, heroY, &imgHeros[heroIndex]);
			updateHero();
			updateEnemy();
			updateBloodBar();
			updateScore();
			checkWin();
			EndBatchDraw();	
			checkOver();
			checkScore();
			fly();
		}
		//Sleep(30);
	}
	system("pause");
	return 0;
}