#include "SculptorCtrl.h"

#ifdef PLATFORM_POSIX
#include <dlfcn.h>
#endif

namespace Upp {

#ifdef PLATFORM_POSIX

#ifdef GUI_GTK
#define Time    XTime
#define Font    XFont
#define Display XDisplay
#define Picture XPicture
#define Status  int
#include <gdk/gdkx.h>
#undef Time
#undef Font
#undef Display
#undef Picture
#undef Status
#else
#ifndef True
#define True 1
#endif
#endif

static XVisualInfo                          *glxvisualinfo = nullptr;
static Colormap                              glxcolormap = 0;
static GLXContext                            glxmastercontext = nullptr;
static ::XDisplay                            *glxdisplay = nullptr;
static unsigned long                         glxmasterwin = 0;
static VectorMap<unsigned long, GLXContext>  glcontexts;

namespace {

constexpr int GLXCONTEXTMAJORVERSIONARB   = 0x2091;
constexpr int GLXCONTEXTMINORVERSIONARB   = 0x2092;
constexpr int GLXCONTEXTPROFILEMASKARB    = 0x9126;
constexpr int GLXCONTEXTCOREPROFILEBITARB = 0x00000001;

typedef GLXContext (*FnGlXCreateContextAttribsARB)(::XDisplay*, GLXFBConfig, GLXContext, Bool, const int*);

GLXContext CreateSharedGLXContext(::XDisplay* dpy, XVisualInfo* vi, GLXContext share)
{
	GLXContext ctx = nullptr;
	int nfb = 0;
	const int fbatt[] = {
		GLX_X_RENDERABLE, True,
		GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
		GLX_RENDER_TYPE, GLX_RGBA_BIT,
		GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
		None
	};
	if(GLXFBConfig *cfgs = glXChooseFBConfig(dpy, vi->screen, fbatt, &nfb)) {
		if(nfb > 0) {
			auto createattribs = (FnGlXCreateContextAttribsARB)glXGetProcAddressARB((const GLubyte*)"glXCreateContextAttribsARB");
			if(createattribs) {
				const int att[] = {
					GLXCONTEXTMAJORVERSIONARB, 3,
					GLXCONTEXTMINORVERSIONARB, 3,
					GLXCONTEXTPROFILEMASKARB,  GLXCONTEXTCOREPROFILEBITARB,
					None
				};
				ctx = createattribs(dpy, cfgs[0], share, True, att);
			}
		}
		XFree(cfgs);
	}
	if(!ctx)
		ctx = glXCreateContext(dpy, vi, share, GL_TRUE);
	return ctx;
}

bool InitSharedGLX(int depthbits, int stencilbits, bool doublebuffering, int msaasamples)
{
	ONCELOCK {
#ifdef GUI_GTK
		if(GdkDisplay *gdpy = gdk_display_get_default())
			glxdisplay = GDK_DISPLAY_XDISPLAY(gdpy);
#elif defined(GUI_X11)
		glxdisplay = Xdisplay;
#endif
		if(!glxdisplay)
			glxdisplay = XOpenDisplay(nullptr);
		if(!glxdisplay)
			return false;

		int samples = msaasamples;

		do {
			Vector<int> attr;
			attr << GLX_RGBA << GLX_DEPTH_SIZE << depthbits
				<< GLX_STENCIL_SIZE << stencilbits;
			if(doublebuffering)
				attr << GLX_DOUBLEBUFFER;
			if(samples > 1)
				attr << GLX_SAMPLE_BUFFERS_ARB << 1 << GLX_SAMPLES_ARB << samples;
			attr << 0;
			samples >>= 1;
			glxvisualinfo = glXChooseVisual(glxdisplay, DefaultScreen(glxdisplay), attr);
		}
		while(!glxvisualinfo && samples > 0);
		
		if(glxvisualinfo) {
			glxcolormap = XCreateColormap(glxdisplay, RootWindow(glxdisplay, glxvisualinfo->screen), glxvisualinfo->visual, AllocNone);
			glxmastercontext = CreateSharedGLXContext(glxdisplay, glxvisualinfo, nullptr);

			XSetWindowAttributes swa;
			swa.colormap = glxcolormap;
			swa.border_pixel = 0;
			swa.event_mask = 0;
			glxmasterwin = XCreateWindow(glxdisplay, RootWindow(glxdisplay, glxvisualinfo->screen),
			                             0, 0, 1, 1, 0, glxvisualinfo->depth, InputOutput,
			                             glxvisualinfo->visual, CWBorderPixel | CWColormap | CWEventMask, &swa);

			if(glxmasterwin && glxmastercontext && glXMakeCurrent(glxdisplay, glxmasterwin, glxmastercontext)) {
				glewExperimental = GL_TRUE;
				glewInit();
				while(glGetError() != GL_NO_ERROR)
					;
				glXMakeCurrent(glxdisplay, None, nullptr);
			}
		}
	}
	return glxdisplay && glxmasterwin && glxmastercontext;
}

typedef int          EglInt;
typedef unsigned int EglEnum;
typedef unsigned int EglBoolean;
typedef void*        EglDisplay;
typedef void*        EglConfig;
typedef void*        EglSurface;
typedef void*        EglContext;
typedef void*        EglNativeDisplay;
typedef void*        EglDevice;

constexpr EglDisplay EGLNODISPLAY          = nullptr;
constexpr EglSurface EGLNOSURFACE          = nullptr;
constexpr EglContext EGLNOCONTEXT          = nullptr;
constexpr EglNativeDisplay EGLDEFAULTTYPE  = nullptr;

constexpr EglInt EGLNONE                   = 0x3038;
constexpr EglInt EGLSURFACETYPE            = 0x3033;
constexpr EglInt EGLPBUFFERBIT             = 0x0001;
constexpr EglInt EGLWIDTH                  = 0x3057;
constexpr EglInt EGLHEIGHT                 = 0x3056;
constexpr EglInt EGLRENDERABLETYPE         = 0x3040;
constexpr EglInt EGLOPENGLBIT              = 0x0008;
constexpr EglEnum EGLOPENGLAPI             = 0x30A2;
constexpr EglInt EGLCONTEXTMAJORVERSION    = 0x3098;
constexpr EglInt EGLCONTEXTMINORVERSION    = 0x30FB;
constexpr EglInt EGLCONTEXTPROFILEMASK     = 0x30FD;
constexpr EglInt EGLCONTEXTCOREPROFILEBIT  = 0x00000001;
constexpr EglEnum EGLPLATFORMDEVICEEXT     = 0x313F;
constexpr EglEnum EGLPLATFORMSURFACELESS   = 0x31DD;

typedef void*      (*FnEglGetProcAddress)(const char*);
typedef EglDisplay (*FnEglGetDisplay)(EglNativeDisplay);
typedef EglDisplay (*FnEglGetPlatformDisplay)(EglEnum, void*, const EglInt*);
typedef EglBoolean (*FnEglQueryDevices)(EglInt, EglDevice*, EglInt*);
typedef EglBoolean (*FnEglInitialize)(EglDisplay, EglInt*, EglInt*);
typedef EglBoolean (*FnEglBindAPI)(EglEnum);
typedef EglBoolean (*FnEglChooseConfig)(EglDisplay, const EglInt*, EglConfig*, EglInt, EglInt*);
typedef EglSurface (*FnEglCreatePbufferSurface)(EglDisplay, EglConfig, const EglInt*);
typedef EglContext (*FnEglCreateContext)(EglDisplay, EglConfig, EglContext, const EglInt*);
typedef EglBoolean (*FnEglDestroyContext)(EglDisplay, EglContext);
typedef EglBoolean (*FnEglMakeCurrent)(EglDisplay, EglSurface, EglSurface, EglContext);
typedef EglContext (*FnEglGetCurrentContext)();

struct HeadlessEGL {
	void*                     lib = nullptr;
	EglDisplay                dpy = EGLNODISPLAY;
	EglSurface                pbf = EGLNOSURFACE;
	EglContext                ctx = EGLNOCONTEXT;
	FnEglMakeCurrent          makecurrent = nullptr;
	FnEglGetCurrentContext    getcurrent = nullptr;
	bool                      ready = false;

	bool Init()
	{
		ONCELOCK {
			dlopen("libOpenGL.so.0", RTLD_NOW | RTLD_GLOBAL);
			lib = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL);
			if(!lib)
				lib = dlopen("libEGL.so", RTLD_LAZY | RTLD_LOCAL);
			if(!lib)
				return false;

			auto getproc        = (FnEglGetProcAddress)dlsym(lib, "eglGetProcAddress");
			auto getdisplay     = (FnEglGetDisplay)dlsym(lib, "eglGetDisplay");
			auto initialize     = (FnEglInitialize)dlsym(lib, "eglInitialize");
			auto bindapi        = (FnEglBindAPI)dlsym(lib, "eglBindAPI");
			auto chooseconfig   = (FnEglChooseConfig)dlsym(lib, "eglChooseConfig");
			auto createpbuffer  = (FnEglCreatePbufferSurface)dlsym(lib, "eglCreatePbufferSurface");
			auto createcontext  = (FnEglCreateContext)dlsym(lib, "eglCreateContext");
			auto destroycontext = (FnEglDestroyContext)dlsym(lib, "eglDestroyContext");
			makecurrent         = (FnEglMakeCurrent)dlsym(lib, "eglMakeCurrent");
			getcurrent          = (FnEglGetCurrentContext)dlsym(lib, "eglGetCurrentContext");

			if(!getdisplay || !initialize || !bindapi || !chooseconfig || !createcontext || !makecurrent)
				return false;

			FnEglGetPlatformDisplay getplat = getproc ? (FnEglGetPlatformDisplay)getproc("eglGetPlatformDisplayEXT") : nullptr;
			if(!getplat)
				getplat = (FnEglGetPlatformDisplay)dlsym(lib, "eglGetPlatformDisplay");

			if(getplat) {
				dpy = getplat(EGLPLATFORMSURFACELESS, EGLDEFAULTTYPE, nullptr);
				if(dpy != EGLNODISPLAY && !initialize(dpy, nullptr, nullptr))
					dpy = EGLNODISPLAY;

				if(dpy == EGLNODISPLAY && getproc) {
					auto querydev = (FnEglQueryDevices)getproc("eglQueryDevicesEXT");
					if(querydev) {
						EglDevice devs[8];
						EglInt ndev = 0;
						if(querydev(8, devs, &ndev)) {
							for(int i = 0; i < ndev; i++) {
								dpy = getplat(EGLPLATFORMDEVICEEXT, devs[i], nullptr);
								if(dpy != EGLNODISPLAY && initialize(dpy, nullptr, nullptr))
									break;
								dpy = EGLNODISPLAY;
							}
						}
					}
				}
			}

			if(dpy == EGLNODISPLAY) {
				dpy = getdisplay(EGLDEFAULTTYPE);
				if(dpy == EGLNODISPLAY || !initialize(dpy, nullptr, nullptr)) {
					dpy = EGLNODISPLAY;
					return false;
				}
			}

			if(!bindapi(EGLOPENGLAPI))
				return false;

			const EglInt minatt[] = {
				EGLRENDERABLETYPE, EGLOPENGLBIT,
				EGLNONE
			};
			const EglInt ctxatt[] = {
				EGLCONTEXTMAJORVERSION, 3,
				EGLCONTEXTMINORVERSION, 3,
				EGLCONTEXTPROFILEMASK,  EGLCONTEXTCOREPROFILEBIT,
				EGLNONE
			};

			EglConfig cfg = nullptr;
			EglInt ncfg = 0;
			if(chooseconfig(dpy, minatt, &cfg, 1, &ncfg) && ncfg > 0 && cfg) {
				ctx = createcontext(dpy, cfg, EGLNOCONTEXT, ctxatt);
				if(ctx == EGLNOCONTEXT)
					ctx = createcontext(dpy, cfg, EGLNOCONTEXT, nullptr);
				if(ctx != EGLNOCONTEXT && !makecurrent(dpy, EGLNOSURFACE, EGLNOSURFACE, ctx)) {
					if(destroycontext)
						destroycontext(dpy, ctx);
					ctx = EGLNOCONTEXT;
				}
			}

			if(ctx == EGLNOCONTEXT && createpbuffer) {
				const EglInt pbcfgatt[] = {
					EGLSURFACETYPE,    EGLPBUFFERBIT,
					EGLRENDERABLETYPE, EGLOPENGLBIT,
					EGLNONE
				};
				ncfg = 0;
				if(chooseconfig(dpy, pbcfgatt, &cfg, 1, &ncfg) && ncfg > 0 && cfg) {
					const EglInt pbatt[] = { EGLWIDTH, 1, EGLHEIGHT, 1, EGLNONE };
					pbf = createpbuffer(dpy, cfg, pbatt);
					if(pbf != EGLNOSURFACE) {
						ctx = createcontext(dpy, cfg, EGLNOCONTEXT, ctxatt);
						if(ctx == EGLNOCONTEXT)
							ctx = createcontext(dpy, cfg, EGLNOCONTEXT, nullptr);
						if(ctx == EGLNOCONTEXT || !makecurrent(dpy, pbf, pbf, ctx)) {
							if(ctx != EGLNOCONTEXT && destroycontext)
								destroycontext(dpy, ctx);
							ctx = EGLNOCONTEXT;
						}
					}
				}
			}

			if(ctx == EGLNOCONTEXT)
				return false;

			glewExperimental = GL_TRUE;
			glewInit();
			while(glGetError() != GL_NO_ERROR)
				;

			makecurrent(dpy, EGLNOSURFACE, EGLNOSURFACE, EGLNOCONTEXT);
			ready = true;
		}
		return ready;
	}
};

HeadlessEGL& GetHeadlessEGL()
{
	static HeadlessEGL egl;
	return egl;
}

}

int64 GetHeadlessEGLContext()
{
	HeadlessEGL& egl = GetHeadlessEGL();
	if(egl.ready && egl.getcurrent)
		return (int64)(intptr_t) egl.getcurrent();
	return 0;
}

void SculptorCtrl::Create()
{
#if defined(GUI_X11) || defined(GUI_GTK)
	MemoryIgnoreLeaksBlock __;

	Ctrl *top = GetTopCtrl();
	if(!top)
		return;

#ifdef GUI_GTK
	GdkWindow *gdk = top->gdk();
	if(!gdk)
		return;

	Window w = gdk_x11_window_get_xid(gdk);
#else
	Window w = top->GetWindow();
#endif

	InitSharedGLX(depthbits, stencilbits, doublebuffering, msaasamples);
	if(!glxvisualinfo || !glxdisplay)
		return;

	XSetWindowAttributes swa;
	swa.colormap = glxcolormap;
	swa.border_pixel = 0;
	swa.event_mask = 0;

	win = XCreateWindow(glxdisplay, w, 0, 0, 1, 1, 0,
						glxvisualinfo->depth, InputOutput, glxvisualinfo->visual,
						CWBorderPixel | CWColormap | CWEventMask, &swa);
						
	if(win) {
		GLXContext ctx = CreateSharedGLXContext(glxdisplay, glxvisualinfo, glxmastercontext);
		if(ctx)
			glcontexts.Add(win, ctx);
	}

	visible = false;
	position = Null;
#endif
}

void SculptorCtrl::Destroy()
{
#if defined(GUI_X11) || defined(GUI_GTK)
	if(win) {
		int idx = glcontexts.Find(win);
		if(idx >= 0) {
			glXDestroyContext(glxdisplay, glcontexts[idx]);
			glcontexts.Remove(idx);
		}
		XDestroyWindow(glxdisplay, win);
		win = 0;
	}
#endif
}

void SculptorCtrl::Sync()
{
#if defined(GUI_X11) || defined(GUI_GTK)
	MemoryIgnoreLeaksBlock __;

	if(win) {
		Rect r = GetScreenView() - GetTopCtrl()->GetScreenRect().TopLeft();
		bool b = IsVisible() && r.GetWidth() > 0 && r.GetHeight() > 0;
		if(b != visible) {
			visible = b;
			position = Null;
			if(b)
				XMapWindow(glxdisplay, win);
			else
				XUnmapWindow(glxdisplay, win);
		}
		if(r != position && visible) {
			position = r;
			XMoveResizeWindow(glxdisplay, win, r.left, r.top, r.Width(), r.Height());
		}
	}
#endif
}

void SculptorCtrl::State(int reason)
{
	switch(reason) {
	case CLOSE:
		Destroy();
		break;
	case OPEN:
		Create();
	default:
		Sync();
		break;
	}
}

void SculptorCtrl::MakeGLContext()
{
	if(!InitSharedGLX(depthbits, stencilbits, doublebuffering, msaasamples))
		GetHeadlessEGL().Init();
}

void SculptorCtrl::CreateContext()
{
	MakeGLContext();
}

void SculptorCtrl::ExecuteGL(Event<> gl, bool swapbuffers)
{
	MemoryIgnoreLeaksBlock __;

#if defined(GUI_X11) || defined(GUI_GTK)
	if(win) {
		int idx = glcontexts.Find(win);
		if(idx < 0)
			return;

		GLXContext ctx = glcontexts[idx];
		glXMakeCurrent(glxdisplay, win, ctx);

		gl();

		if(swapbuffers)
			glXSwapBuffers(glxdisplay, win);
		else
			glFlush();

		glXMakeCurrent(glxdisplay, None, nullptr);
		return;
	}
#endif

	if(InitSharedGLX(depthbits, stencilbits, doublebuffering, msaasamples)) {
		if(!glXMakeCurrent(glxdisplay, glxmasterwin, glxmastercontext))
			return;

		gl();
		glFlush();
		glXMakeCurrent(glxdisplay, None, nullptr);
		return;
	}

	HeadlessEGL& egl = GetHeadlessEGL();
	if(!egl.Init())
		return;

	if(!egl.makecurrent(egl.dpy, egl.pbf, egl.pbf, egl.ctx))
		return;

	gl();
	glFlush();
	egl.makecurrent(egl.dpy, EGLNOSURFACE, EGLNOSURFACE, EGLNOCONTEXT);
}

void SculptorCtrl::Paint(Draw& w)
{
#if defined(GUI_X11) || defined(GUI_GTK)
	Size sz = GetSize();
	if(sz.cx == 0 || sz.cy == 0 || !win)
		return;
		
	if(int i = glcontexts.Find(win); i >= 0)
		ExecuteGL([&] { DoRender(); }, doublebuffering);
#endif
}

#endif

}