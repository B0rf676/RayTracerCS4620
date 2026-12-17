#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <compile_shader_program.h>
#include <iostream>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "file_util.h"
#include "triangleVertices.h"
#include "roomVertices.h"
#include "screenVertices.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "load_texture.h"

using namespace std;

const char *vertexShaderSource = load_file("vertex.glsl");

const char *fragmentShaderTealSource = load_file("fragment.glsl");

const char *passthroughVertexShaderSource = load_file("passthroughVertex.glsl");
const char *backgroundFragmentShaderSource = load_file("backgroundFragment.glsl");
const char *foregroundFragmentShaderSource = load_file("foregroundFragment.glsl");

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}

vector<float> loadOBJ(const string& filepath){

    struct Vec2 {float u,v;};
    struct Vec3 {float x, y, z;};

    vector<Vec3> temp_pos;
    vector<Vec2> temp_uvs;
    vector<Vec3> temp_norms;
    vector<float> OBJVertices;

    ifstream file(filepath);
    if(!file.is_open()){
        return OBJVertices;
    }

    string line;

    //Reading through the file
    while(getline(file, line)){
        istringstream iss(line);
        string prefix;
        iss >> prefix;

        //expect a lot of if statements because I am a hack

        if(prefix == "v"){
            Vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            temp_pos.push_back(pos);
        } 
        else if(prefix == "vt"){
            Vec2 uvs;
            iss >> uvs.u >> uvs.v;
            temp_uvs.push_back(uvs);
        }
        else if(prefix == "vn"){
            Vec3 norms;
            iss >> norms.x >> norms.y >> norms.z;
            temp_norms.push_back(norms);
        }
        else if(prefix == "f"){
            vector<vector<float>> faceVerts;
            string temp;

            while(iss >> temp){
                istringstream tempStream(temp);
                string indexStr;
                int vIndex = 0;
                int vtIndex = 0;
                int vnIndex = 0;

                if (getline(tempStream, indexStr, '/') && !indexStr.empty()){
                    vIndex = stoi(indexStr);
                } 

                if (getline(tempStream, indexStr, '/') && !indexStr.empty()){
                    vtIndex = stoi(indexStr);
                } 

                if (getline(tempStream, indexStr, '/') && !indexStr.empty()){
                    vnIndex = stoi(indexStr);
                } 

                if(vIndex < 0){
                    vIndex = temp_pos.size() + vIndex + 1;
                }

                if(vtIndex < 0){
                    vtIndex = temp_uvs.size() + vtIndex + 1;
                }

                if(vnIndex < 0){
                    vnIndex = temp_norms.size() + vnIndex + 1;
                }

                Vec3 pos = (vIndex > 0) ? temp_pos[vIndex - 1] : Vec3{0, 0, 0};
                Vec2 uv = (vtIndex > 0) ? temp_uvs[vtIndex - 1] : Vec2{0, 0};
                Vec3 nrms = (vnIndex > 0) ? temp_norms[vnIndex - 1] : Vec3{0, 1, 0};

                faceVerts.push_back({pos.x, pos.y, pos.z, uv.u, uv.v, nrms.x, nrms.y, nrms.z});
            }

            for(size_t i = 1; i + 1 < faceVerts.size(); ++i){
                for(int corner : {0, (int)i, (int) i + 1}){
                    OBJVertices.insert(OBJVertices.end(), faceVerts[corner].begin(), faceVerts[corner].end());
                }
            }
        }
    }

    return OBJVertices;

}

int main()
{
    if (!glfwInit())
    {
        std::cerr << "CRITICAL ERROR: Failed to initialize GLFW framework" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    GLFWwindow *window = glfwCreateWindow(mode->width, mode->height, "CSCI 4620", NULL, NULL);

    if (!window)
    {
        std::cerr << "CRITICAL ERROR: Failed to create OS Window via GLFW" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "CRITICAL ERROR: GLAD failed to map system OpenGL driver pointers" << std::endl;
        return -1;
    }

    unsigned int shaderProgramTriangle = compileShaderProgram(vertexShaderSource, fragmentShaderTealSource);
    unsigned int backgroundShaderProgramTriangle = compileShaderProgram(passthroughVertexShaderSource, backgroundFragmentShaderSource);
    unsigned int foregroundShaderProgramTriangle = compileShaderProgram(passthroughVertexShaderSource, foregroundFragmentShaderSource);

    unsigned int crateTextureID = load_texture("./images/crate.png");
    unsigned int plantTextureID = load_texture("./images/potted_plant_64x64_claude.png");
    unsigned int handTextureID = load_texture("./images/hand_empty_64x64_claude.png");
    unsigned int teaTextureID = load_texture("./images/TeaPartyPink.jpg");

    stbi_set_flip_vertically_on_load(true);

    unsigned int houseTextureID = load_texture("./images/House.png");

    //First Object
    unsigned int VAO_Triangle, VBO_Triangle;
    glGenVertexArrays(1, &VAO_Triangle);
    glGenBuffers(1, &VBO_Triangle);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Triangle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangleVertices), triangleVertices, GL_STATIC_DRAW);
    glBindVertexArray(VAO_Triangle);

    //Positions
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    //UVs
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //Normals
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    //Second Object
    unsigned int VAO_Triangle_room, VBO_Triangle_room;
    glGenVertexArrays(1, &VAO_Triangle_room);
    glGenBuffers(1, &VBO_Triangle_room);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Triangle_room);
    glBufferData(GL_ARRAY_BUFFER, sizeof(roomVertices), roomVertices, GL_STATIC_DRAW);
    glBindVertexArray(VAO_Triangle_room);

    //Positions
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    //UVs
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //Normals
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    //Third/OBJ Object
    vector<float> OBJVertices = loadOBJ("./objs/test.obj");
    int OBJVertexCount = OBJVertices.size() / 8;

    unsigned int VAO_OBJ, VBO_OBJ;
    glGenVertexArrays(1, &VAO_OBJ);
    glGenBuffers(1, &VBO_OBJ);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_OBJ);
    glBufferData(GL_ARRAY_BUFFER, OBJVertices.size() * sizeof(float), OBJVertices.data(), GL_STATIC_DRAW);
    glBindVertexArray(VAO_OBJ);

    //Positions
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    //UVs
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //Normals
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(2);

    //Fifth Object
    vector<float> teaVertices = loadOBJ("./objs/TeaParty.obj");
    int teaVertexCount = teaVertices.size() / 8;

    unsigned int VAO_TEA, VBO_TEA;
    glGenVertexArrays(1, &VAO_TEA);
    glGenBuffers(1, &VBO_TEA);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_TEA);
    glBufferData(GL_ARRAY_BUFFER, teaVertices.size() * sizeof(float), teaVertices.data(), GL_STATIC_DRAW);
    glBindVertexArray(VAO_TEA);

    //Positions
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    //UVs
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //Normals
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(3);

    //Fourth Object
    unsigned int VAO_Triangle_screen, VBO_Triangle_screen;
    glGenVertexArrays(1, &VAO_Triangle_screen);
    glGenBuffers(1, &VBO_Triangle_screen);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Triangle_screen);
    glBufferData(GL_ARRAY_BUFFER, sizeof(screenVertices), screenVertices, GL_STATIC_DRAW);
    glBindVertexArray(VAO_Triangle_screen);

    //UVs
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)(0 * sizeof(float)));
    glEnableVertexAttribArray(0);

    //Tea Party Animation
    struct Animframe{
        unsigned int VAO;
        unsigned int VBO;
        int vertexCount;
    };

    vector<Animframe> animFrames;
    int totalFrames = 96;

    for(int i = 1; i <= totalFrames; i++){
        char path[128];
        snprintf(path, sizeof(path), "./objs./anims/TeaPartyFrame%04d.obj", i);

        vector<float> verts = loadOBJ(path);
        Animframe frame;
        frame.vertexCount = verts.size() / 8;

        glGenVertexArrays(1, &frame.VAO);
        glGenBuffers(1, &frame.VBO);
        glBindVertexArray(frame.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, frame.VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
        glEnableVertexAttribArray(2);

        animFrames.push_back(frame);
    };

    int modelToWorldPointer = glGetUniformLocation(shaderProgramTriangle, "modelToWorld");
    int worldToCameraPointer = glGetUniformLocation(shaderProgramTriangle, "worldToCamera");
    int projectionPointer = glGetUniformLocation(shaderProgramTriangle, "projection");
    int toClippingSpacePointer = glGetUniformLocation(shaderProgramTriangle, "toClippingSpace");

    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    float FOV = 45;
    float radians = FOV/360 * 2 * 3.14f;
    float aspectRatio = 1600/1200.0f;
    float top = nearPlane * tan(radians/2);
    float right = top * aspectRatio;
    float scale = 2.0f;

    float modelToWorld[] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, -20,
        0, 0, 0, 1
    };

    float modelToWorld_room[] = {
        30, 0, 0,  0, 
        0,  1, 0,  0, 
        0,  0, 30, 0, 
        0,  0, 0,  1, 
    };

    float modelToWorld_OBJ[] = {
        1, 0, 0, -7,
        0, 1, 0, 0,
        0, 0, 1, -15, 
        0, 0, 0, 1
    };

    float modelToWorld_TEA[] = {
        scale, 0, 0, -5,
        0, scale, 0, -3.0f,
        0, 0, scale, -15, 
        0, 0, 0, 1
    };

    float worldToCamera[] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };

    float projection[] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, (nearPlane + farPlane), (nearPlane * farPlane),
        0, 0, -1, 0
    };

    float toClippingSpace[] = {
        nearPlane/right, 0, 0, 0,
        0, nearPlane/top, 0, 0,
        0, 0, -2/(farPlane - nearPlane), -(farPlane + nearPlane) / (farPlane - nearPlane),
        0, 0, 0, 1
    };

    glEnable(GL_DEPTH_TEST);

    float camera_right_x = 1;
    float camera_right_z = 0;

    float camera_forward_x = 0;
    float camera_forward_z = -1;

    float camera_x = 0;
    float camera_z = 0;

    float speed = 3.f;

    float rotation = 0;
    float objRotation = 0;
    float objSpeed = 0.5;

    float animTimer = 0.0f;
    float animFPS = 24.0f;

    double mouse_x = 0;
    double mouse_y = 0;
    bool last_hover = false;

    double lastTime = glfwGetTime();

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    while (!glfwWindowShouldClose(window))
    {

        double now = glfwGetTime();
        float deltaTime = now - lastTime;
        lastTime = now;

        if(glfwGetWindowAttrib(window, GLFW_HOVERED)){
            double x;
            double y;

            glfwGetCursorPos(window, &x, &y);

            if(last_hover){
                //Rotation
                double delta_x = x - mouse_x;
                double delta_y = y - mouse_y;

                rotation -= delta_x * 6.0f * deltaTime;
            }
            else{

            }
            last_hover = true;
            mouse_x = x;
            mouse_y = y;
        }
        else{
            last_hover = false;
        }

        float c = cos(rotation);
        float s = sin(rotation);

        camera_right_x = c;
        camera_right_z = -s;
        camera_forward_x = -s;
        camera_forward_z = -c;

        //Update
        if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){

            camera_x -= camera_right_x * speed * deltaTime;
            camera_z -= camera_right_z * speed * deltaTime;
        }

        if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){

            camera_x += camera_right_x * speed * deltaTime;
            camera_z += camera_right_z * speed * deltaTime;
        }

        if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){

            camera_x += camera_forward_x * speed * deltaTime;
            camera_z += camera_forward_z * speed * deltaTime;
        }

        if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){

            camera_x -= camera_forward_x * speed * deltaTime;
            camera_z -= camera_forward_z * speed * deltaTime;
        }

        if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS){
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }

        //Camera position
        worldToCamera[3] = -(c * camera_x - s * camera_z);
        worldToCamera[11] = -(s * camera_x + c * camera_z);

        worldToCamera[0] = c;
        worldToCamera[2] = -s;

        worldToCamera[8] = s;
        worldToCamera[10] = c;

        //Draw
        glClearColor(0.f, 0.f, 0.f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //Background
        glDisable(GL_DEPTH_TEST);
        glUseProgram(backgroundShaderProgramTriangle);
        glBindVertexArray(VAO_Triangle_screen);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glEnable(GL_DEPTH_TEST);

        glClear(GL_DEPTH_BUFFER_BIT);

        //First Object
        glUseProgram(shaderProgramTriangle);

        // glActiveTexture(GL_TEXTURE0);
        // glBindTexture(GL_TEXTURE_2D, plantTextureID);

        // float billboardX = modelToWorld[3];
        // float billboardZ = modelToWorld[11];

        // float offsetX = billboardX - camera_x;
        // float offsetZ = billboardZ - camera_z;

        // float angle = atan2(offsetZ, offsetX);
        // angle += 3.14/2;

        // modelToWorld[0] = cos(angle);
        // modelToWorld[2] = -sin(angle);
        // modelToWorld[8] = sin(angle);
        // modelToWorld[10] = cos(angle);

        // glUniformMatrix4fv(modelToWorldPointer, 1, GL_TRUE, modelToWorld);
        // glUniformMatrix4fv(worldToCameraPointer, 1, GL_TRUE, worldToCamera);
        // glUniformMatrix4fv(projectionPointer, 1, GL_TRUE, projection);
        // glUniformMatrix4fv(toClippingSpacePointer, 1, GL_TRUE, toClippingSpace);

        // glBindVertexArray(VAO_Triangle);
        // glDrawArrays(GL_TRIANGLES, 0, 6);

        // //Second Object
        glUseProgram(shaderProgramTriangle);

        // glActiveTexture(GL_TEXTURE0);
        // glBindTexture(GL_TEXTURE_2D, crateTextureID);

        // glUniformMatrix4fv(modelToWorldPointer, 1, GL_TRUE, modelToWorld_room);
        // glUniformMatrix4fv(worldToCameraPointer, 1, GL_TRUE, worldToCamera);
        // glUniformMatrix4fv(projectionPointer, 1, GL_TRUE, projection);
        // glUniformMatrix4fv(toClippingSpacePointer, 1, GL_TRUE, toClippingSpace);

        // glBindVertexArray(VAO_Triangle_room);
        // glDrawArrays(GL_TRIANGLES, 0, 24);

        //OBJ Cube Object
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, houseTextureID);

        objRotation += objSpeed * deltaTime;

        modelToWorld_OBJ[0] = cos(objRotation);
        modelToWorld_OBJ[2] = -sin(objRotation);
        modelToWorld_OBJ[8] = sin(objRotation);
        modelToWorld_OBJ[10] = cos(objRotation);

        glUniformMatrix4fv(modelToWorldPointer, 1, GL_TRUE, modelToWorld_OBJ);
        glUniformMatrix4fv(worldToCameraPointer, 1, GL_TRUE, worldToCamera);
        glUniformMatrix4fv(projectionPointer, 1, GL_TRUE, projection);
        glUniformMatrix4fv(toClippingSpacePointer, 1, GL_TRUE, toClippingSpace);

        glBindVertexArray(VAO_OBJ);
        glDrawArrays(GL_TRIANGLES, 0, OBJVertexCount);

        //OBJ Tea Party Object
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, teaTextureID);

        glUniformMatrix4fv(modelToWorldPointer, 1, GL_TRUE, modelToWorld_TEA);
        glUniformMatrix4fv(worldToCameraPointer, 1, GL_TRUE, worldToCamera);
        glUniformMatrix4fv(projectionPointer, 1, GL_TRUE, projection);
        glUniformMatrix4fv(toClippingSpacePointer, 1, GL_TRUE, toClippingSpace);

        // glBindVertexArray(VAO_TEA);
        // glDrawArrays(GL_TRIANGLES, 0, teaVertexCount);

        animTimer += deltaTime;
        int currentFrame = (int)(animTimer * animFPS) % animFrames.size();

        glBindVertexArray(animFrames[currentFrame].VAO);
        glDrawArrays(GL_TRIANGLES, 0, animFrames[currentFrame].vertexCount);


        //Draw foreground
        // glClear(GL_DEPTH_BUFFER_BIT);
        // glDisable(GL_DEPTH_TEST);
        // glUseProgram(foregroundShaderProgramTriangle);
        // glActiveTexture(GL_TEXTURE0);
        // glBindTexture(GL_TEXTURE_2D, handTextureID);

        // glBindVertexArray(VAO_Triangle_screen);
        // glDrawArrays(GL_TRIANGLES, 0, 6);
        // glEnable(GL_DEPTH_TEST);
    
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO_Triangle);
    glDeleteBuffers(1, &VBO_Triangle);
    glDeleteBuffers(1, &VAO_OBJ);
    glDeleteProgram(shaderProgramTriangle);

    glfwTerminate();
    return 0;
}