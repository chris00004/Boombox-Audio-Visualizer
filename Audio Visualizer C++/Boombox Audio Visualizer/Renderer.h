#pragma once
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glew.h>  
#include <GL/freeglut.h>
#endif
#include <string>
#include <vector>
#include "Mesh.h"   
#include "AudioSystem.h"

class Renderer {
public:
    Renderer();

    void init();
    //sets up lighting
    void setupLight(GLfloat lightCol[], GLfloat lightPos[], GLfloat spotDir[], int lightID);
    //load assests
    void setupAssets(const char* meshPath, const char* meshTexPath, const char* groundTexPath);
    //allow rendering UI
    void setRenderSetting2D();
    //allow drawing 3D
    void setRenderSetting3D();
    //draw mesh
    void drawMesh(int boomBoxEffect, float lerpAmp, float lerpFreq);
    //draw ground plane
    void drawPlane();

private:
   
    Mesh myMesh;              
    GLuint meshTexture;
    GLuint groundTexture;   

    GLfloat ambientLight[4];
    GLfloat specularLight[4];
};