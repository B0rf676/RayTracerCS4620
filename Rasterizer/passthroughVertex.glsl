#version 330 core

layout (location = 0) in vec2 aUV;

out vec2 uv;

void main(){
    gl_Position = vec4(aUV, 1.0f, 1.0f); 
    uv = aUV;
}