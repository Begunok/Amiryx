#pragma once

// The two images are embedded; startup never reads the working directory.
class AmiryxStartupSplash {
public:
    explicit AmiryxStartupSplash(SDL_Window* window) : window_(window) {}
    AmiryxStartupSplash(const AmiryxStartupSplash&)=delete;
    AmiryxStartupSplash& operator=(const AmiryxStartupSplash&)=delete;

    bool start(const char* capture) {
        SDL_PumpEvents();
        int width=0, height=0;
        SDL_GL_GetDrawableSize(window_, &width, &height);
        if(width<=0 || height<=0) return false;
        glPushAttrib(GL_TEXTURE_BIT);
        const std::string png=tinygltf::base64_decode(kAmiryxSplashBase64);
        logo_=load(reinterpret_cast<const unsigned char*>(png.data()),int(png.size()));
        if(logo_) ring_=load(kAmiryxLoadingPng,int(sizeof kAmiryxLoadingPng));
        glPopAttrib();
        if(!logo_) return false;
        started_=SDL_GetTicks();
        draw(0, capture);
        return true;
    }

    Uint32 elapsed() const { return SDL_GetTicks()-started_; }

    void draw(Uint32 time, const char* capture=nullptr) const {
        if(!logo_) return;
        SDL_PumpEvents();
        int width=0, height=0;
        SDL_GL_GetDrawableSize(window_, &width, &height);
        if(width<=0 || height<=0) return;
        glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT |
                     GL_CURRENT_BIT | GL_VIEWPORT_BIT | GL_TRANSFORM_BIT);
        glViewport(0,0,width,height);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        // Same edge color as the supplied ring frame.
        glClearColor(29.f/255.f,31.f/255.f,57.f/255.f,1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glEnable(GL_TEXTURE_2D);
        glColor4f(1,1,1,1);

        const float side=std::min(width*.90f,height*.72f);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        quad(logo_,width,height,0,height*.11f,side/2,0,0,0,1,1);
        glDisable(GL_BLEND);

        if(ring_) {
            const float size=std::min(width*.14f,height*.13f);
            const float angle=float(time%1100)*(6.28318530718f/1100.f);
            // Sample a square around the ring and rotate it in pixel space,
            // so the circle stays round on ultrawide and Retina windows.
            quad(ring_,width,height,0,-height*.35f,size/2,angle,.275f,.20f,.725f,.80f);
        }

        if(capture && width<=4096 && height<=4096) {
            std::vector<unsigned char> image(size_t(width)*height*4);
            glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,image.data());
            stbi_flip_vertically_on_write(1);
            auto write=[](void* context,void* data,int n) {
                std::fwrite(data,1,size_t(n),static_cast<FILE*>(context));
            };
            if(FILE* out=AssetOpen(capture,"wb")) {
                stbi_write_png_to_func(write,out,width,height,4,image.data(),width*4);
                std::fclose(out);
            }
            stbi_flip_vertically_on_write(0);
        }

        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glPopAttrib();
        SDL_GL_SwapWindow(window_);
    }

    // Call before the OpenGL context is destroyed on both paths.
    void close() {
        if(logo_) glDeleteTextures(1,&logo_);
        if(ring_) glDeleteTextures(1,&ring_);
        logo_=ring_=0;
    }

private:
    static GLuint load(const unsigned char* data, int length) {
        int width=0,height=0,channels=0;
        auto* pixels=stbi_load_from_memory(data,length,&width,&height,&channels,4);
        if(!pixels) return 0;
        GLuint texture=0;
        glGenTextures(1,&texture);
        if(texture) {
            glBindTexture(GL_TEXTURE_2D,texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        }
        stbi_image_free(pixels);
        return texture;
    }

    static void quad(GLuint texture, float width, float height, float cx, float cy,
                     float half, float angle, float u0, float v0, float u1, float v1) {
        const float c=std::cos(angle), s=std::sin(angle);
        auto vertex=[=](float x,float y,float u,float v) {
            glTexCoord2f(u,v);
            glVertex2f(2*(cx+x*c-y*s)/width,2*(cy+x*s+y*c)/height);
        };
        glBindTexture(GL_TEXTURE_2D,texture);
        glBegin(GL_TRIANGLE_STRIP);
        vertex(-half, half,u0,v0);
        vertex(-half,-half,u0,v1);
        vertex( half, half,u1,v0);
        vertex( half,-half,u1,v1);
        glEnd();
    }

    SDL_Window* window_;
    GLuint logo_=0, ring_=0;
    Uint32 started_=0;
};
