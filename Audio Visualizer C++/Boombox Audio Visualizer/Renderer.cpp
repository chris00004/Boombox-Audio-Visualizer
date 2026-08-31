#include "Renderer.h"
#include "AudioSystem.h"
#include "TextureLoader.h"

Renderer::Renderer(){}

void Renderer::init()
{
	glEnable(GL_LIGHTING);
	//set light properties
	ambientLight[0] = ambientLight[1] = ambientLight[2] = 0.2f; ambientLight[3] = 0.1f;
	specularLight[0] = specularLight[1] = specularLight[2] = specularLight[3] = 1.0f;
}

void Renderer::setupLight(GLfloat lightCol[], GLfloat lightPos[], GLfloat spotDir[], int lightID)
{
	GLenum currentLight;
	//enable corrent light
	switch (lightID)
	{
	case 0:
		glEnable(GL_LIGHT0);
		currentLight = GL_LIGHT0;
		break;
	case 1:
		glEnable(GL_LIGHT1);
		currentLight = GL_LIGHT1;
		break;
	case 2:
		glEnable(GL_LIGHT2);
		currentLight = GL_LIGHT2;
		break;
	case 3:
		glEnable(GL_LIGHT3);
		currentLight = GL_LIGHT3;
		break;
	case 4:
		glEnable(GL_LIGHT4);
		currentLight = GL_LIGHT4;
		break;
	}

	//enable ambient, diffuse, specular components
	glLightfv(currentLight, GL_AMBIENT, ambientLight);
	glLightfv(currentLight, GL_DIFFUSE, lightCol);
	glLightfv(currentLight, GL_SPECULAR, lightCol);

	//normalize light angle 
	float length = std::sqrt(spotDir[0] * spotDir[0] + spotDir[1] * spotDir[1] + spotDir[2] * spotDir[2]);
	spotDir[0] /= length;
	spotDir[1] /= length;
	spotDir[2] /= length;

	//set light position and angle
	glLightfv(currentLight, GL_POSITION, lightPos);
	glLightfv(currentLight, GL_SPOT_DIRECTION, spotDir);
	// cone angle in degrees
	glLightf(currentLight, GL_SPOT_CUTOFF, 40.0f);
	//light concentration
	glLightf(currentLight, GL_SPOT_EXPONENT, 6.0f);
}

void Renderer::setupAssets(const char *meshPath, const char* meshTexPath, const char* groundTexPath)
{
	//setup mesh material
	GLfloat mat_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat mat_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
	glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
	glMaterialf(GL_FRONT, GL_SHININESS, 80.0f);

	//load mecsh & textures
	myMesh.loadFromOBJ(meshPath);
	meshTexture = LoadTexture(meshTexPath);
	groundTexture = LoadTexture(groundTexPath);
}

void Renderer::drawMesh(int boomBoxEffect, float lerpAmp, float lerpFreq)
{
	//bind texture
	glBindTexture(GL_TEXTURE_2D, meshTexture);
	glPushMatrix();

	//handle boombox scaling effect
	switch (boomBoxEffect)
	{
	case 0: // amplitude
		glScalef(1.5f - lerpAmp, lerpAmp * 1.5f, 1.5f - lerpAmp);
		break;
	case 1: //frequency
		glScalef(2.0f - (lerpFreq/2.0f), (lerpFreq/1.5f)-0.5f, 2.0f - (lerpFreq/2.0f));
		break;
	}
	myMesh.draw();
	glPopMatrix();
}

void Renderer::drawPlane()
{
	glPushMatrix();
	glBindTexture(GL_TEXTURE_2D, groundTexture);

	//set plane position
	glTranslatef(0.0f, 0.0f, 0.0f);

	//rotate to be flat on ground
	glRotatef(-90, 1, 0, 0);

	//scale plane
	glScalef(11.0f, 11.0f, 1.0f);

	//setup plane vertices & draw quad
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0); glVertex3f(-1, -1, 0);
	glTexCoord2f(1, 0); glVertex3f(1, -1, 0);
	glTexCoord2f(1, 1); glVertex3f(1, 1, 0);
	glTexCoord2f(0, 1); glVertex3f(-1, 1, 0);
	glEnd();
	glPopMatrix();
}

void Renderer::setRenderSetting2D()
{
	//diable 3D properties
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_LIGHTING);
	glDisable(GL_DEPTH_TEST);

	//enable 2D properties
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, 1280, 0, 720);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
}

void Renderer::setRenderSetting3D()
{
	//return back to 3D rendering
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_TEXTURE_2D);
	glEnable(GL_DEPTH_TEST);
}