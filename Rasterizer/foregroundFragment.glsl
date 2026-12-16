#version 330 core

in vec2 uv;

out vec4 FragColor;

uniform sampler2D texture0;

void main()
{
   if(uv.y > -.75){
        if(uv.y < -0.5 && (uv.x > -0.125f && uv.x < 0.125)){
             FragColor = texture(texture0, (uv * -1.f));
        }
        else discard;
   }
   else{
      FragColor = vec4(0.8f, 0.0f, 0.0f, 1.0f);
   }
}