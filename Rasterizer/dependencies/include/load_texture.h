#pragma once

unsigned int load_texture(const char* path){

    unsigned int textureID;

    glGenTextures(1, &textureID);

    int width, height, number_of_channels;
    unsigned char* data = stbi_load(path, &width, &height, &number_of_channels, 0);

    GLenum format;
    if(number_of_channels == 1){
        format = GL_RED;
    }

    if(number_of_channels == 3){
        format = GL_RGB;
    }

    if(number_of_channels == 4){
        format = GL_RGBA;
    }

    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);

    return textureID;

}