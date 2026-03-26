/*
 *  Controls:
 *    Mouse drag   – orbit camera
 *    Scroll       – zoom
 *    T / G        – raise / lower threshold
 *    R            – reset particles
 *    1-4          – switch emitter pattern
 *    Space        – pause / resume
 *    ESC          – quit
 */

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <ctime>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

#ifdef USEGLEW
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

// ── Maths helpers (no GLM dependency) ───────────────────────────────────────

struct vec3 { float x,y,z; };
static vec3 v3(float x,float y,float z){ return {x,y,z}; }
static vec3 operator+(vec3 a,vec3 b){ return {a.x+b.x,a.y+b.y,a.z+b.z}; }
static vec3 operator-(vec3 a,vec3 b){ return {a.x-b.x,a.y-b.y,a.z-b.z}; }
static vec3 operator*(vec3 a,float s){ return {a.x*s,a.y*s,a.z*s}; }
static float dot(vec3 a,vec3 b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
static vec3 cross(vec3 a,vec3 b){ return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
static vec3 normalize(vec3 v){ float l=sqrtf(dot(v,v)); return l>1e-8f?v*(1.f/l):v3(0,0,0); }

// Column-major 4×4
struct mat4 { float m[16]; };

static mat4 mat4_identity(){
    mat4 r; memset(&r,0,sizeof(r));
    r.m[0]=r.m[5]=r.m[10]=r.m[15]=1.f;
    return r;
}
static mat4 mat4_perspective(float fovDeg,float aspect,float zn,float zf){
    float f=1.f/tanf(fovDeg*3.14159265f/360.f);
    mat4 r; memset(&r,0,sizeof(r));
    r.m[0]=f/aspect; r.m[5]=f;
    r.m[10]=(zf+zn)/(zn-zf); r.m[11]=-1.f;
    r.m[14]=2.f*zf*zn/(zn-zf);
    return r;
}
static mat4 mat4_lookAt(vec3 eye,vec3 center,vec3 up){
    vec3 f=normalize(center-eye);
    vec3 s=normalize(cross(f,up));
    vec3 u=cross(s,f);
    mat4 r=mat4_identity();
    r.m[0]=s.x; r.m[4]=s.y; r.m[8] =s.z;
    r.m[1]=u.x; r.m[5]=u.y; r.m[9] =u.z;
    r.m[2]=-f.x;r.m[6]=-f.y;r.m[10]=-f.z;
    r.m[12]=-dot(s,eye); r.m[13]=-dot(u,eye); r.m[14]=dot(f,eye);
    return r;
}


static float randf(){ return (float)rand()/(float)RAND_MAX; }
static float randf_range(float lo,float hi){ return lo+(hi-lo)*randf(); }

struct Particle {
    vec3  pos;
    vec3  vel;
    float life;     // 1 = just born, 0 = dead
    float maxLife;
};

static const int MAX_PARTICLES = 4096;
static std::vector<Particle> particles(MAX_PARTICLES);
static int emitterMode = 1;

static void emitParticle(Particle& p){
    float speed = 0.6f;
    switch(emitterMode){
        default:
        case 1: // fountain
            p.pos = v3(randf_range(-0.05f,0.05f), 0.f, randf_range(-0.05f,0.05f));
            p.vel = v3(randf_range(-0.3f,0.3f), randf_range(1.5f,2.5f), randf_range(-0.3f,0.3f));
            break;
        case 2: // ring
        {
            float a = randf()*6.2832f;
            p.pos = v3(cosf(a)*0.8f, 0.2f, sinf(a)*0.8f);
            p.vel = v3(cosf(a)*speed, randf_range(0.8f,1.5f), sinf(a)*speed);
            break;
        }
        case 3: // explosion
            p.pos = v3(0,0.5f,0);
            { vec3 d=normalize(v3(randf()-0.5f,randf()-0.5f,randf()-0.5f));
              p.vel = d * randf_range(1.f,3.f); }
            break;
        case 4: // rain
            p.pos = v3(randf_range(-2.f,2.f), 3.f, randf_range(-2.f,2.f));
            p.vel = v3(0, randf_range(-3.f,-1.5f), 0);
            break;
    }
    p.maxLife = randf_range(1.5f, 3.5f);
    p.life    = 1.f;
}

static void initParticles(){
    for(auto& p : particles) emitParticle(p);
    // Stagger initial lives so they don't all spawn at once
    for(auto& p : particles) p.life = randf();
}

static void updateParticles(float dt){
    vec3 gravity = v3(0, -1.2f, 0);
    for(auto& p : particles){
        p.life -= dt / p.maxLife;
        if(p.life <= 0.f){ emitParticle(p); continue; }
        p.vel = p.vel + gravity * dt;
        p.pos = p.pos + p.vel * dt;
    }
}


static std::string readFile(const char* path){
    std::ifstream f(path);
    if(!f.is_open()){ fprintf(stderr,"Cannot open %s\n",path); return ""; }
    std::stringstream ss; ss << f.rdbuf(); return ss.str();
}

static GLuint compileShader(GLenum type, const char* src, const char* label){
    GLuint s = glCreateShader(type);
    glShaderSource(s,1,&src,NULL);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char buf[1024]; glGetShaderInfoLog(s,sizeof(buf),NULL,buf);
        fprintf(stderr,"[%s] compile error:\n%s\n",label,buf);
    }
    return s;
}

static GLuint buildProgram(const char* vsFile, const char* gsFile, const char* fsFile){
    std::string vsSrc = readFile(vsFile);
    std::string fsSrc = readFile(fsFile);
    GLuint vs = compileShader(GL_VERTEX_SHADER,   vsSrc.c_str(), vsFile);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSrc.c_str(), fsFile);
    GLuint gs = 0;
    if(gsFile){
        std::string gsSrc = readFile(gsFile);
        gs = compileShader(GL_GEOMETRY_SHADER, gsSrc.c_str(), gsFile);
    }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    if(gs) glAttachShader(prog, gs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if(!ok){
        char buf[1024]; glGetProgramInfoLog(prog,sizeof(buf),NULL,buf);
        fprintf(stderr,"Link error:\n%s\n",buf);
    }
    glDeleteShader(vs);
    if(gs) glDeleteShader(gs);
    glDeleteShader(fs);
    return prog;
}


static int winW = 1280, winH = 720;
static float camYaw = 0.3f, camPitch = 0.35f, camDist = 5.f;
static double lastMX, lastMY;
static bool dragging = false;
static bool paused   = false;
static float threshold = 0.28f;
static float softness  = 0.08f;

// FBO for the additive field pass
static GLuint fbo, fboTex, fboDepth;

static void createFBO(){
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &fboTex);
    glBindTexture(GL_TEXTURE_2D, fboTex);
    glTexImage2D(GL_TEXTURE_2D,0, GL_RGBA16F, winW, winH, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);

    glGenRenderbuffers(1, &fboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, fboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, winW, winH);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, fboDepth);

    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        fprintf(stderr, "FBO incomplete!\n");

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void resizeFBO(){
    glBindTexture(GL_TEXTURE_2D, fboTex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,winW,winH,0,GL_RGBA,GL_FLOAT,NULL);
    glBindRenderbuffer(GL_RENDERBUFFER, fboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, winW, winH);
}

static void framebufferSizeCB(GLFWwindow*, int w, int h){
    if(w<1||h<1) return;
    winW=w; winH=h;
    glViewport(0,0,w,h);
    resizeFBO();
}

static void mouseButtonCB(GLFWwindow* win, int btn, int act, int){
    if(btn==GLFW_MOUSE_BUTTON_LEFT){
        dragging = (act==GLFW_PRESS);
        glfwGetCursorPos(win, &lastMX, &lastMY);
    }
}
static void cursorPosCB(GLFWwindow*, double x, double y){
    if(!dragging) return;
    camYaw   += (float)(x-lastMX)*0.005f;
    camPitch += (float)(y-lastMY)*0.005f;
    if(camPitch > 1.5f) camPitch = 1.5f;
    if(camPitch < -1.5f) camPitch = -1.5f;
    lastMX=x; lastMY=y;
}
static void scrollCB(GLFWwindow*, double, double dy){
    camDist -= (float)dy*0.3f;
    if(camDist<1.f) camDist=1.f;
    if(camDist>20.f) camDist=20.f;
}
static void keyCB(GLFWwindow* win, int key, int, int act, int){
    if(act!=GLFW_PRESS) return;
    switch(key){
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(win,1); break;
        case GLFW_KEY_T: threshold += 0.02f; printf("threshold %.3f\n",threshold); break;
        case GLFW_KEY_G: threshold -= 0.02f; if(threshold<0.01f)threshold=0.01f;
                         printf("threshold %.3f\n",threshold); break;
        case GLFW_KEY_R: initParticles(); break;
        case GLFW_KEY_SPACE: paused = !paused; break;
        case GLFW_KEY_1: emitterMode=1; initParticles(); break;
        case GLFW_KEY_2: emitterMode=2; initParticles(); break;
        case GLFW_KEY_3: emitterMode=3; initParticles(); break;
        case GLFW_KEY_4: emitterMode=4; initParticles(); break;
    }
}


int main(){
    srand((unsigned)time(NULL));

    if(!glfwInit()){ fprintf(stderr,"GLFW init failed\n"); return 1; }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* win = glfwCreateWindow(winW, winH, "Metaball Particles", NULL, NULL);
    if(!win){ fprintf(stderr,"Window creation failed\n"); glfwTerminate(); return 1; }
    glfwMakeContextCurrent(win);

#ifdef USEGLEW
    glewExperimental = GL_TRUE;
    if(glewInit() != GLEW_OK){ fprintf(stderr,"GLEW init failed\n"); return 1; }
#endif

    glfwSetFramebufferSizeCallback(win, framebufferSizeCB);
    glfwSetMouseButtonCallback(win, mouseButtonCB);
    glfwSetCursorPosCallback(win, cursorPosCB);
    glfwSetScrollCallback(win, scrollCB);
    glfwSetKeyCallback(win, keyCB);

    printf("OpenGL %s\n", glGetString(GL_VERSION));
    GLuint particleProg  = buildProgram("particle.vert", "particle.geom", "particle.frag");
    GLuint thresholdProg = buildProgram("threshold.vert", NULL, "threshold.frag");

    // Particle shader uniforms
    GLint uPView  = glGetUniformLocation(particleProg, "uView");
    GLint uPProj  = glGetUniformLocation(particleProg, "uProj");

    // Threshold shader uniforms
    GLint uTField      = glGetUniformLocation(thresholdProg, "uFieldTex");
    GLint uTThreshold  = glGetUniformLocation(thresholdProg, "uThreshold");
    GLint uTSoftness   = glGetUniformLocation(thresholdProg, "uSoftness");
    GLint uTResolution = glGetUniformLocation(thresholdProg, "uResolution");
    // Interleaved: pos(3) vel(3) life(1) = 7 floats per particle
    GLuint pVAO, pVBO;
    glGenVertexArrays(1, &pVAO);
    glGenBuffers(1, &pVBO);
    glBindVertexArray(pVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pVBO);
    glBufferData(GL_ARRAY_BUFFER, MAX_PARTICLES * 7 * sizeof(float), NULL, GL_STREAM_DRAW);
    // pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)0);
    // vel
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)(3*sizeof(float)));
    // life
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)(6*sizeof(float)));
    glBindVertexArray(0);

    GLuint fsVAO;
    glGenVertexArrays(1, &fsVAO);
    createFBO();

    initParticles();

    double prevTime = glfwGetTime();
    std::vector<float> gpuBuf(MAX_PARTICLES * 7);

    while(!glfwWindowShouldClose(win)){
        double now = glfwGetTime();
        float dt = (float)(now - prevTime);
        prevTime = now;
        if(dt > 0.05f) dt = 0.05f;   // clamp large spikes

        // Update
        if(!paused) updateParticles(dt);

        // Upload particle data
        int alive = 0;
        for(int i=0;i<MAX_PARTICLES;i++){
            const Particle& p = particles[i];
            if(p.life <= 0.f) continue;
            int o = alive * 7;
            gpuBuf[o+0]=p.pos.x; gpuBuf[o+1]=p.pos.y; gpuBuf[o+2]=p.pos.z;
            gpuBuf[o+3]=p.vel.x; gpuBuf[o+4]=p.vel.y; gpuBuf[o+5]=p.vel.z;
            gpuBuf[o+6]=p.life;
            alive++;
        }
        glBindBuffer(GL_ARRAY_BUFFER, pVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, alive*7*sizeof(float), gpuBuf.data());

        // Camera
        float cx = cosf(camPitch)*sinf(camYaw)*camDist;
        float cy = sinf(camPitch)*camDist + 1.0f;
        float cz = cosf(camPitch)*cosf(camYaw)*camDist;
        mat4 view = mat4_lookAt(v3(cx,cy,cz), v3(0,0.8f,0), v3(0,1,0));
        mat4 proj = mat4_perspective(50.f, (float)winW/(float)winH, 0.1f, 100.f);

        // ── Pass 1: render particle field into FBO with additive blend ──
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, winW, winH);
        glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);    // additive
        glDisable(GL_DEPTH_TEST);       // all particles contribute

        glUseProgram(particleProg);
        glUniformMatrix4fv(uPView, 1, GL_FALSE, view.m);
        glUniformMatrix4fv(uPProj, 1, GL_FALSE, proj.m);

        glBindVertexArray(pVAO);
        glDrawArrays(GL_POINTS, 0, alive);

        // ── Pass 2: threshold / iso-surface on screen ───────────────────
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, winW, winH);
        glClearColor(0.02f, 0.02f, 0.04f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glUseProgram(thresholdProg);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboTex);
        glUniform1i(uTField, 0);
        glUniform1f(uTThreshold, threshold);
        glUniform1f(uTSoftness, softness);
        glUniform2f(uTResolution, (float)winW, (float)winH);

        glBindVertexArray(fsVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glDisable(GL_BLEND);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteProgram(particleProg);
    glDeleteProgram(thresholdProg);
    glDeleteBuffers(1, &pVBO);
    glDeleteVertexArrays(1, &pVAO);
    glDeleteVertexArrays(1, &fsVAO);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &fboTex);
    glDeleteRenderbuffers(1, &fboDepth);

    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
