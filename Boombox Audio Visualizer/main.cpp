#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glew.h>  
#include <GL/freeglut.h>
#endif
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include "Mesh.h"
#include "Renderer.h"
#include "TextureLoader.h"
#include "AudioSystem.h"
#include "FFTAnalyzer.h"
#include "sndfile.h"
#include <iostream>
#include <string>
#include <algorithm>
#include <cctype>

#include <windows.h>
#include <shellapi.h>

//mesh and textures
Mesh myMesh;
GLuint meshTexture;
GLuint groundTexture;

Renderer renderer;

//light 0 -> purple
GLfloat light0Color[] = { 2.4f, 0.0f, 3.0f, 1.0f };
GLfloat lightPos0[] = { -12.0f, 20.0f, 8.0f, 1.0f };
GLfloat spotDir0[] = { 12.0f, -20.0f, -8.0f };

//lihgt 1 -> green
GLfloat light1Color[] = { 0.0f, 2.0f, 1.6f, 1.0f };
GLfloat lightPos1[] = { 16.0f, 2.0f, 6.0f, 1.0f };
GLfloat spotDir1[] = { -10.0f, -8.0f, -10.0f };

//camera params
float cameraAngle = 0.0f;
float cameraDistance = 15.0f;
float cameraHeight = 12.0f;
float FOV;

//audio params
AudioSystem audio;
FFTAnalyzer fft(2048);
std::string wavFile;
float amplitude = 0.0f;
float smoothAmplitude = 0.0f;
float lerpAmp;
float frequency;
float compressedFreq = 0.0f;
//float smoothFreq = 0.0f;
float lerpFreq;
float alpha = 0.12f;
int boomBoxEffect = 0; // 0->amplitude / 1->frequency
float aspectRatio = (float)1280 / 720;

const char* windowName = "Boombox Audio Visualizer";

WNDPROC originalWndProc = nullptr;
bool fileDropped = false;
std::string droppedPath;

bool isWavFile(const std::string& path) 
{
	if (path.size() < 4) return false;

	// last 4 chars -> .wav
	std::string ext = path.substr(path.size() - 4); 
	std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); } );

	return ext == ".wav";
}

LRESULT CALLBACK DropWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) 
{
	if (msg == WM_DROPFILES) 
	{
		HDROP hDrop = (HDROP)wParam;
		char path[MAX_PATH];

		// take the first file dropped in case multiple are dropped
		DragQueryFileA(hDrop, 0, path, MAX_PATH); 
		if (isWavFile(path))
		{
			droppedPath = path;
			fileDropped = true;
			DragFinish(hDrop);
			return 0;
		}
	}
	return CallWindowProc(originalWndProc, hwnd, msg, wParam, lParam);
}

void enableDragDrop() 
{
	HWND hwnd = FindWindowA(nullptr, windowName); // matches glutCreateWindow title
	if (!hwnd) return;

	DragAcceptFiles(hwnd, TRUE);
	originalWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)DropWndProc);
}

void drawText(float x, float y, const std::string& text)
{
	glRasterPos2f(x, y);
	for (char c : text)
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}

void Reshape(int w, int h)
{
	glViewport(0, 0, w, h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(FOV, aspectRatio, 0.1, 100.0);
}

void keyboard(unsigned char key, int x, int y)
{
	switch (key)
	{
	case 27: // ESC 
		exit(0);
		break;
	case ' ': // SPACE
		boomBoxEffect++;
		if (boomBoxEffect > 1) boomBoxEffect = 0;
		break;
	default:
		break;
	}
}

void Init()
{
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_DEPTH_TEST);

	renderer.init();
	renderer.setupLight(light0Color, lightPos0, spotDir0, 0);
	renderer.setupLight(light1Color, lightPos1, spotDir1, 1);
	renderer.setupAssets("boomBox.obj", "boomBoxBaseColor.jpg", "ground.png");

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

void Display()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	//handles camera FOV
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(FOV, aspectRatio, 0.1, 100.0);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	//camera orbits what its looking at
	float camX = cameraDistance * sin(cameraAngle * 3.14159f / 180.0f);
	float camZ = cameraDistance * cos(cameraAngle * 3.14159f / 180.0f);

	//cam position, look at position, oritentation direction
	gluLookAt(camX, cameraHeight, camZ,
		0.0, 3.0, 0.0,
		0.0, 1.0, 0.0);

	renderer.drawMesh(boomBoxEffect, lerpAmp, lerpFreq);
	renderer.drawPlane();

	//enable 2d rendering
	renderer.setRenderSetting2D();

	//draw boombox UI
	glColor3f(1.0f, 1.0f, 0.0f);
	if (boomBoxEffect == 0) drawText(50, 50, "Audio Effect [SPACE toggle]: Amplitude: " + std::to_string(amplitude) + " dB");
	else if (boomBoxEffect == 1) drawText(50, 50, "Audio Effect [SPACE toggle]: Frequency: " + std::to_string(frequency) + " Hz");
	drawText(50, 25, "Drag & Drop .WAV files to play them" );

	//enable 3d rendering
	renderer.setRenderSetting3D();

	glutSwapBuffers();
}

void update(int value)
{
	//check if user dragged audio file
	if (fileDropped) {
		fileDropped = false;
		audio.stop();
		wavFile = droppedPath;
		audio.loadWav(wavFile);
		audio.play(true);
	}

	//lerped freq & amp values for smoother animation
	lerpAmp = std::lerp(lerpAmp, smoothAmplitude, 0.5f);
	lerpFreq = std::lerp(lerpFreq, compressedFreq, 0.75f);

	// Rotate the camera around the scene
	cameraAngle += 1.0f; if (cameraAngle > 360.0f) cameraAngle -= 360.0f;
	
	// change cam FOV effect
	if (boomBoxEffect == 0) FOV = 50.0f * (1.0f + lerpAmp);
	else if (boomBoxEffect == 1) FOV = 50.0f * (lerpFreq/1.5f);

	gluPerspective(FOV, aspectRatio, 0.1, 100.0);

	//get amplitude
	amplitude = audio.getRawAmplitude();

	//get smooth amplitude
	smoothAmplitude = audio.getSmoothedAmplitude();

	//get frequency
	frequency = audio.getFrequency(fft);

	//get compressed frequency
	compressedFreq = audio.getCompressedFrequency(audio.getSmoothedFrequency(frequency,alpha));

	glutPostRedisplay();
	glutTimerFunc(16, update, 0); // ~60 FPS
} 

int main(int argc, char** argv)
{
	//load and play audio file
#pragma region Music Tracks
	wavFile = "cc0-beat.wav";
#pragma endregion
	audio.loadWav(wavFile);
	audio.play(true);

	//initialize glut & setup window
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
	glutInitWindowSize(1280, 720);
	glutCreateWindow( windowName );
	enableDragDrop();

	//force Glew to initilize
	#ifndef __APPLE__
	glewExperimental = GL_TRUE;
	GLenum err = glewInit();
	if (err != GLEW_OK) {
		fprintf(stderr, "GLEW Error: %s\n", glewGetErrorString(err));
		return -1;
	}
	#endif

	Init();
	glutDisplayFunc(Display);
	glutReshapeFunc(Reshape);
	glutTimerFunc(0, update, 0);
	glutKeyboardFunc(keyboard);
	glutMainLoop();
	return 0;
}

