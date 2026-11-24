#ifndef _Upp_SculptorCtrl_h_
#define _Upp_SculptorCtrl_h_

#include <CtrlCore/CtrlCore.h>
#include <Xform3D/Xform3D.h>

#ifdef PLATFORM_POSIX
#define Time    XTime
#define Font    XFont
#define Display XDisplay
#define Picture XPicture
#define Status  int
#endif

#define GLEW_STATIC
#define GLEW_NO_GLU

#include <plugin/glew/glew.h>

#ifdef PLATFORM_WIN32
#include <plugin/glew/wglew.h>
#endif

#include <GL/gl.h>

#ifdef PLATFORM_POSIX
#include <GL/glx.h>
#undef Status
#undef Picture
#undef Time
#undef Font
#undef Display
#endif

namespace Upp {

#include "Model.h"
#include "Pipeline.h"
#include "Scene.h"

class SculptorCtrl : public Ctrl {
public:
    typedef SculptorCtrl CLASSNAME;

    SculptorCtrl();
    SculptorCtrl(int depthbits, int stencilbits = 8, bool doublebuffer = true, int samples = 0);
    virtual ~SculptorCtrl();

    static void   SetDepthBits(int bits)                 { depthbits = bits; }
    static void   SetStencilBits(int bits)               { stencilbits = bits; }
    static void   SetDoubleBuffering(bool enable = true) { doublebuffering = enable; }
    static void   SetMSAA(int samples = 1)               { msaasamples = samples; }

    static void   SetDefaultShaderCache(const String& dir) { GLPipeline::defaultshadercachedir = dir; GLPipeline::defaultshadercache = !dir.IsEmpty(); }
    static String GetDefaultShaderCache()                  { return GLPipeline::defaultshadercachedir; }
    static void   EnableDefaultShaderCache(bool b = true)  { GLPipeline::defaultshadercache = b; }
    static void   DisableDefaultShaderCache()              { GLPipeline::defaultshadercache = false; }
    static bool   IsDefaultShaderCacheEnabled()            { return GLPipeline::defaultshadercache; }
    static void   ClearDefaultShaderCache()                { GLPipeline::ClearDefaultShaderCache(); }

    SculptorCtrl& SetShaderCache(const String& dir)        { glpipeline.shadercachedir = dir; glpipeline.shadercache = !dir.IsEmpty(); return *this; }
    SculptorCtrl& SetShaderCache(bool b = true)            { glpipeline.shadercache = b; return *this; }
    String        GetShaderCache() const                   { return Nvl(glpipeline.shadercachedir, GLPipeline::defaultshadercachedir); }
    bool          IsShaderCacheEnabled() const             { return glpipeline.IsShaderCacheEnabled(); }
    void          ClearShaderCache() const                 { glpipeline.ClearShaderCache(); }

    static void   CreateContext();
    static Size   CurrentViewport()                        { return currentviewport; }
    static void   SetCurrentViewport();

    virtual Image MouseEvent(int event, Point p, int zdelta, dword keyflags) override;
    SculptorCtrl& RedirectMouse(Ctrl *target)              { mousetarget = target; return *this; }
    void          ExecuteGL(Event<> gl, bool swapbuffers = false);

    Size          GetRenderSize() const                    { return Nvl(glpipeline.viewsize, GetSize()); }
    static Size   SizeFromDPI(double widthmm, double heightmm, int dpi = 300);
    Image         RenderToImage(Size sz, bool transparent = false, int msaa = 4, int supersample = 1);
    Image         RenderToImage(int cx, int cy, bool transparent = false, int msaa = 4, int supersample = 1) { return RenderToImage(Size(cx, cy), transparent, msaa, supersample); }
    Image         RenderToPrintImage(double widthmm, double heightmm, int dpi = 300, bool transparent = true, int msaa = 8, int supersample = 2);

    void          SetShader(const String& name, const String& vshader, const String& fshader);
    void          SetShader(const String& name, const String& vshader, const String& fshader, bool cache);
    void          AddShader(const String& name, const String& vshader, const String& fshader);
    void          AddShader(const String& name, const String& vshader, const String& fshader, bool cache);
    void          RemoveShader(const String& name);
    void          ClearShaders();
    
    void          SetPostProcess(const String& fshader);
    void          SetPostProcess(const String& fshader, bool cache);
    void          ClearPostProcess();

	void          RemoveTexture(int64 tid);
	void          ClearTextures();

    virtual void  InitScene()                              { WhenInitScene();    }
    SculptorCtrl& InitScene(Event<> cb)                    { WhenInitScene = cb; initialized = false; return *this; }
    void          ClearScene()                             { glpipeline.Clear(); }
    virtual void  Render(GLScene& scene)                   { WhenRender(scene);  }
    SculptorCtrl& Render(Event<GLScene&> cb)               { WhenRender = cb;    return *this; }
    
    Event<>         WhenInitScene;
    Event<GLScene&> WhenRender;

private:
    static void   MakeGLContext();
    void          InitPipeline();
    void          DoRender();
    void          Init();

    static int    depthbits;
    static int    stencilbits;
    static bool   doublebuffering;
    static int    msaasamples;

    static Size   currentviewport;

    Ptr<Ctrl>     mousetarget;
    GLPipeline    glpipeline;
    bool          initialized = false;

#ifdef PLATFORM_WIN32
public:
    void          Refresh()                                { pane.Refresh(); }
    
private:
    struct GLPane : DHCtrl {
        friend class SculptorCtrl;
        SculptorCtrl *ctrl;
        HGLRC      glcontext = NULL;

        GLPane()                                           { NoWantFocus(); }
        ~GLPane()                                          { Destroy(); }

        virtual void    State(int reason) final;
        virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) final;
        virtual Image   MouseEvent(int event, Point p, int zdelta, dword keyflags) final;
        virtual void    Pen(Point p, const PenInfo& pen, dword keyflags) final;

        void            Destroy();
        void            ExecuteGL(HDC hdc, Event<> render, bool swapbuffers);
        void            ExecuteGL(Event<> render, bool swapbuffers);
    };

    friend struct GLPane;
    GLPane pane;
#endif

#ifdef PLATFORM_POSIX
private:
    unsigned long win = 0;
    bool          visible = false;
    Rect          position;

    void          Create();
    void          Sync();
    void          Destroy();

    virtual void  State(int reason) final;
    virtual void  Paint(Draw& w) final;
#endif
};

int64 GetCurrentGLContext();

}

#endif