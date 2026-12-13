#pragma once

// Startup artwork is compiled in so the editor can be launched from any directory.
// Called on the editor's SDL thread with a current OpenGL 2.1 context.
// A missing drawable or failed decode is nonfatal and never delays startup.
inline bool ShowAmiryxStartupSplash(SDL_Window* window, const char* testCapture) {
    SDL_PumpEvents();
    int width=0, height=0;
    SDL_GL_GetDrawableSize(window, &width, &height);
    if(width<=0 || height<=0) return false;

    int imageWidth=0, imageHeight=0, channels=0;
    auto* pixels=stbi_load_from_memory(kAmiryxSplashJpeg, int(sizeof kAmiryxSplashJpeg),
                                       &imageWidth, &imageHeight, &channels, 4);
    if(!pixels) return false;

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT |
                 GL_CURRENT_BIT | GL_VIEWPORT_BIT | GL_TRANSFORM_BIT);
    GLuint texture=0;
    glGenTextures(1, &texture);
    if(!texture) { stbi_image_free(pixels); glPopAttrib(); return false; }
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imageWidth, imageHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);

    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(.02f, .05f, .08f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Contain the complete artwork, including the wordmark, at any aspect ratio.
    const float scale=.93f*std::min(float(width)/imageWidth, float(height)/imageHeight);
    const float x=scale*imageWidth/width, y=scale*imageHeight/height;
    glEnable(GL_TEXTURE_2D);
    glColor4f(1,1,1,1);
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(0,0); glVertex2f(-x, y);
    glTexCoord2f(0,1); glVertex2f(-x,-y);
    glTexCoord2f(1,0); glVertex2f( x, y);
    glTexCoord2f(1,1); glVertex2f( x,-y);
    glEnd();

    if(testCapture && width<=4096 && height<=4096) {
        std::vector<unsigned char> image(size_t(width)*height*4);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,image.data());
        stbi_flip_vertically_on_write(1);
        auto write=[](void* context,void* data,int n) {
            std::fwrite(data,1,size_t(n),static_cast<FILE*>(context));
        };
        if(FILE* out=AssetOpen(testCapture,"wb")) {
            stbi_write_png_to_func(write,out,width,height,4,image.data(),width*4);
            std::fclose(out);
        }
        stbi_flip_vertically_on_write(0);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
    glDeleteTextures(1, &texture);
    SDL_GL_SwapWindow(window);
    return true;
}
