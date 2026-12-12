// SPDX-License-Identifier: GPL-3.0-or-later
#include <EGL/egl.h>
#include <GLES3/gl32.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"failed line %d: %s\n",__LINE__,#x); exit(1);} } while(false)

GLuint stage(GLenum kind, std::string path, bool probe) {
    std::ifstream f(path);
    CHECK(f.good());
    std::string code=std::getenv("PEEL_TEST_ES31") ?
        "#version 310 es\n#extension GL_EXT_texture_buffer : enable\n"
        "#extension GL_EXT_gpu_shader5 : enable\n#extension GL_EXT_shader_io_blocks : enable\n" :
        "#version 320 es\n";
    code+=std::string(std::istreambuf_iterator<char>(f),{});
    if(probe && kind==GL_FRAGMENT_SHADER) {
        auto pos=code.find("gl_FragDepth = depth;");
        CHECK(pos!=std::string::npos);
        code.insert(pos,"color = vec4(depth,depth,depth,1.0);\n");
    }
    GLuint s=glCreateShader(kind);
    auto ptr=code.c_str();
    glShaderSource(s,1,&ptr,nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[4096]{};glGetShaderInfoLog(s,sizeof log,nullptr,log);fprintf(stderr,"%s: %s\n",path.c_str(),log);exit(1);}
    return s;
}
using Image=std::array<unsigned char,64*64*4>;
Image draw(std::string vert,std::string frag,bool probe) {
    auto p=glCreateProgram();
    auto vs=stage(GL_VERTEX_SHADER,vert,false), fs=stage(GL_FRAGMENT_SHADER,frag,probe);
    glAttachShader(p,vs);
    glAttachShader(p,fs);
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){char log[4096]{};glGetProgramInfoLog(p,sizeof log,nullptr,log);fprintf(stderr,"%s %s: %s\n",vert.c_str(),frag.c_str(),log);exit(1);}
    glDeleteShader(vs);glDeleteShader(fs);
    Image out{};
    if(probe) {
        glUseProgram(p);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
        CHECK(glGetError()==GL_NO_ERROR);
        glUseProgram(0);
    }
    glDeleteProgram(p);
    return out;
}
int main(){
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    CHECK(eglInitialize(d,nullptr,nullptr));
    EGLConfig c;
    EGLint n;
    EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE,8,EGL_BLUE_SIZE,8,EGL_GREEN_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    CHECK(eglChooseConfig(d,attr,&c,1,&n) && n==1);
    EGLint size[]={EGL_WIDTH,64,EGL_HEIGHT,64,EGL_NONE};
    EGLint ver[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    auto s=eglCreatePbufferSurface(d,c,size);
    auto ctx=eglCreateContext(d,c,EGL_NO_CONTEXT,ver);
    CHECK(eglMakeCurrent(d,s,s,ctx));
    printf("GLSL ES %s on %s %s\n",std::getenv("PEEL_TEST_ES31")?"310":"320",glGetString(GL_RENDERER),glGetString(GL_VERSION));
    glViewport(0,0,64,64);
    GLuint bufs[3];
    glGenBuffers(3,bufs);
    float params[1024]={0,0,-.45f,.1f};
    for(int i=1;i<=2;i++) {
        glBindBuffer(GL_UNIFORM_BUFFER,bufs[i]);
        glBufferData(GL_UNIFORM_BUFFER,sizeof params,params,GL_STATIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER,i,bufs[i]);
    }
    const float triangle[]={-.5f,-.5f,-.1f,.5f, 1.5f,-1.5f,-1.25f,1.5f, 0,1,-.55f,1};
    glBindBuffer(GL_ARRAY_BUFFER,bufs[0]);
    glBufferData(GL_ARRAY_BUFFER,sizeof triangle,triangle,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
    for(std::string z:{"W","Z"}) {
        Image result[2];
        for(int i=0;i<2;i++){
            const auto dir="build/"+std::to_string(i)+"/";
            for(std::string v:{"main","sep","program"})
                draw(dir+v+".vert",dir+(v=="sep"?"sep":"main")+z+".frag",false);
            result[i]=draw(dir+"main.vert",dir+"main"+z+".frag",true);
        }
        int delta=0, pixels=0;
        for(int i=0;i<64*64;i++){
            delta=std::max(delta,std::abs(int(result[0][4*i])-result[1][4*i]));
            pixels+=result[1][4*i]>0;
        }
        printf("%s-buffer pixels=%d max_depth_delta_8bit=%d\n",z.c_str(),pixels,delta);
        CHECK(pixels==2048 && delta<=1);
    }
    puts("PASS 12 generated shader pairs and 4 depth draws");
    eglTerminate(d);
}
