#version 330 core

in vec2 uv;

out vec4 FragColor;

void main(){
    if(uv.y > 0){
        FragColor = vec4(vec3(.0f * 0.8f * 1.0f) * (uv.y * 0.5f + 0.5f), 10.f);
    }
    else{
        FragColor = vec4(0.0f, 0.39f, 0.0f, 1.0f);
    }
}