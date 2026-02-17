#include "Game4.h"
#include <GL/glut.h>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cmath>

using namespace std;
extern int currentGame;

static int W = 900, H = 600;
static const int START_TIME = 30;
static const int MAX_MOVES  = 20;
static const float PI = 3.14159265359f;


struct Card {
    float x, y;
    int id;
    bool open;
    bool matched;


    float flip;        // 0 = back, 1 = front
    float targetFlip;
};


static vector<Card> cards;
static int first = -1, second = -1;
static int flipA = -1, flipB = -1;
static bool lockInput = false;

static int moves = 0;
static int matches = 0;
static int timeLeft = START_TIME;
static bool gameOver = false;


static void drawText(float x, float y, const string& s)
{
    glRasterPos2f(x, y);
    for (char c : s)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}

static void rect(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glVertex2f(x,y);
    glVertex2f(x+w,y);
    glVertex2f(x+w,y+h);
    glVertex2f(x,y+h);
    glEnd();
}

static void drawCircle(float cx, float cy, float r, int seg = 32)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= seg; i++) {
        float a = 2 * PI * i / seg;
        glVertex2f(cx + cos(a) * r, cy + sin(a) * r);
    }
    glEnd();
}


static void drawStar(float cx,float cy,float s)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx,cy);
    for(int i=0;i<=10;i++){
        float a = PI*i/5 - PI/2;
        float r = (i%2==0)?s:s*0.45f;
        glVertex2f(cx+cos(a)*r, cy+sin(a)*r);
    }
    glEnd();
}

static void drawHeart(float cx,float cy,float s)
{
    drawCircle(cx-s*0.25f, cy+s*0.15f, s*0.22f);
    drawCircle(cx+s*0.25f, cy+s*0.15f, s*0.22f);
    glBegin(GL_TRIANGLES);
    glVertex2f(cx-s*0.5f, cy+s*0.15f);
    glVertex2f(cx+s*0.5f, cy+s*0.15f);
    glVertex2f(cx, cy-s*0.6f);
    glEnd();
}

static void drawDiamond(float cx,float cy,float s)
{
    glBegin(GL_QUADS);
    glVertex2f(cx, cy+s);
    glVertex2f(cx+s, cy);
    glVertex2f(cx, cy-s);
    glVertex2f(cx-s, cy);
    glEnd();
}

static void drawClover(float cx,float cy,float s)
{
    drawCircle(cx-s*0.25f, cy+s*0.10f, s*0.22f);
    drawCircle(cx+s*0.25f, cy+s*0.10f, s*0.22f);
    drawCircle(cx,           cy-s*0.15f, s*0.22f);
}


void flipBackTimerGame4(int)
{
    if (flipA != -1 && flipB != -1) {
        cards[flipA].open = false;
        cards[flipB].open = false;
        cards[flipA].targetFlip = 0.0f;
        cards[flipB].targetFlip = 0.0f;
    }
    flipA = flipB = -1;
    first = second = -1;
    lockInput = false;
}


void initGame4()
{
    srand((unsigned)time(0));

    cards.clear();
    moves = matches = 0;
    timeLeft = START_TIME;
    gameOver = false;
    first = second = -1;
    flipA = flipB = -1;
    lockInput = false;

    vector<int> ids;
    for (int i = 0; i < 6; i++) {
        ids.push_back(i);
        ids.push_back(i);
    }
    random_shuffle(ids.begin(), ids.end());

    float startX = -0.75f;
    float startY =  0.25f;
    float w = 0.35f, h = 0.35f, gap = 0.05f;

    int k = 0;
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 4; c++) {
            cards.push_back({
                startX + c * (w + gap),
                startY - r * (h + gap),
                ids[k++],
                false,
                false,
                0.0f,   // flip
                0.0f    // targetFlip
            });
        }
    }
}


void displayGame4()
{
    glDisable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1,1,-1,1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* Background */
    glBegin(GL_QUADS);
    glColor3f(0.08f,0.10f,0.16f); glVertex2f(-1,-1);
    glColor3f(0.08f,0.10f,0.16f); glVertex2f( 1,-1);
    glColor3f(0.18f,0.22f,0.32f); glVertex2f( 1, 1);
    glColor3f(0.18f,0.22f,0.32f); glVertex2f(-1, 1);
    glEnd();

    /* Cards */
    for (auto &c : cards) {


        c.flip += (c.targetFlip - c.flip) * 0.18f;

        float cx = c.x + 0.175f;
        float cy = c.y + 0.175f;

        float scaleX = fabs(0.5f - c.flip) * 2.0f;
        if (scaleX < 0.05f) scaleX = 0.05f;

        glPushMatrix();
        glTranslatef(cx, cy, 0);
        glScalef(scaleX, 1.0f, 1.0f);
        glTranslatef(-cx, -cy, 0);

        if (c.flip < 0.5f) {
            glColor3f(0.45f,0.1f,0.15f);
            rect(c.x, c.y, 0.35f, 0.35f);
        } else {
            if (c.matched) glColor3f(0.2f,0.7f,0.3f);
            else           glColor3f(0.85f,0.75f,0.3f);

            rect(c.x, c.y, 0.35f, 0.35f);

            glColor3f(1,1,1);
            float s = 0.09f;

            switch(c.id){
                case 0: drawStar(cx,cy,s); break;
                case 1: drawHeart(cx,cy,s); break;
                case 2: drawCircle(cx,cy,s); break;
                case 3: drawDiamond(cx,cy,s); break;
                case 4: drawClover(cx,cy,s); break;
                case 5: drawCircle(cx,cy,s*0.6f); break;
            }
        }

        glPopMatrix();
    }


    glColor3f(1,1,1);
    drawText(-0.95f, 0.90f, "Moves: " + to_string(moves) + "/" + to_string(MAX_MOVES));
    drawText(-0.95f, 0.82f, "Matches: " + to_string(matches) + "/6");
    drawText( 0.70f, 0.90f, "Time: " + to_string(timeLeft));

    if (gameOver) {
        glColor3f(1,0,0);
        drawText(-0.15f, 0.00f, "YOU WIN!!");
        glColor3f(1,1,1);
        drawText(-0.22f,-0.12f,"Press R to Restart");
        drawText(-0.22f, -0.20f, "Press H to go Hub");

    }

    glutSwapBuffers();
}

void updateGame4(int)
{
    static int frameCounter = 0;
    if (gameOver) return;

    frameCounter++;
    if (frameCounter >= 60) {
        frameCounter = 0;
        timeLeft--;

        if (timeLeft <= 0 || moves >= MAX_MOVES) {
            timeLeft = 0;
            gameOver = true;
        }
    }
}


void keyboardGame4(unsigned char key, int, int)
{
    if (key == 'r' || key == 'R')
        initGame4();
        if (key == 'h' || key == 'H') {
    currentGame = 0;   // return to hub
}

}

void mouseGame4(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN || lockInput || gameOver)
        return;

   // float fx = (2.0f * x) / W - 1.0f;
   // float fy = 1.0f - (2.0f * y) / H;
   float fx = (2.0f * x) / glutGet(GLUT_WINDOW_WIDTH)  - 1.0f;
float fy = 1.0f - (2.0f * y) / glutGet(GLUT_WINDOW_HEIGHT);


    for (int i = 0; i < (int)cards.size(); i++) {
        Card &c = cards[i];

        if (!c.open && !c.matched &&
            fx > c.x && fx < c.x + 0.35f &&
            fy > c.y && fy < c.y + 0.35f)
        {
            c.open = true;
            c.targetFlip = 1.0f;

            if (first == -1) {
                first = i;
            }
            else if (second == -1) {
                second = i;
                moves++;

                if (cards[first].id == cards[second].id) {
                   if (!cards[first].matched && !cards[second].matched) {
        cards[first].matched  = true;
        cards[second].matched = true;
        matches++;
    }
                    first = second = -1;
                } else {
                    lockInput = true;
                    flipA = first;
                    flipB = second;
                    glutTimerFunc(600, flipBackTimerGame4, 0);
                }
            }
            break;
        }
    }
}

void reshapeGame4(int w, int h)
{
    W = w;
    H = h;

    glViewport(0, 0, w, h);
}

