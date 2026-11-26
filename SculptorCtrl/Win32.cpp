#include "SculptorCtrl.h"

namespace Upp {

#ifdef PLATFORM_WIN32

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

static PIXELFORMATDESCRIPTOR glpfd;
static int                   glpixelformat = 0;
static HWND                  glmasterhwnd = nullptr;
static HDC                   glmasterhdc = nullptr;
static HGLRC                 glmastercontext = nullptr;

static HGLRC CreateSharedGLContext(HDC hdc, HGLRC share)
{
	HGLRC ctx = nullptr;
	if(WGLEW_ARB_create_context && wglCreateContextAttribsARB) {
		const int att[] = {
			WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
			WGL_CONTEXT_MINOR_VERSION_ARB, 3,
			WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
			0
		};
		ctx = wglCreateContextAttribsARB(hdc, share, att);
	}
	if(!ctx) {
		ctx = wglCreateContext(hdc);
		if(ctx && share)
			wglShareLists(share, ctx);
	}
	return ctx;
}

void SculptorCtrl::MakeGLContext()
{
	ONCELOCK {
		WNDCLASSA wc;
		memset(&wc, 0, sizeof(wc));
		wc.style         = CS_OWNDC;
		wc.lpfnWndProc   = DefWindowProcA;
		wc.hInstance     = GetModuleHandleA(nullptr);
		wc.lpszClassName = "SculptorGLHiddenWindow";
		RegisterClassA(&wc);

		for(int pass = 0; pass < 2; pass++) {
			HWND hwnd = CreateWindowA(wc.lpszClassName, "Fake Window",
									WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
									0, 0, 1, 1, nullptr, nullptr,
									wc.hInstance, nullptr);
			if(!hwnd)
				return;
			
			HDC hdc = ::GetDC(hwnd);
			if(!hdc)
				return;
			
			memset(&glpfd, 0, sizeof(glpfd));
			if(pass == 0) {
				glpfd.nSize = sizeof(glpfd);
				glpfd.nVersion = 1;
				glpfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
				glpfd.iPixelType = PFD_TYPE_RGBA;
				glpfd.cColorBits = 32;
				glpfd.cAlphaBits = 8;
				glpfd.cDepthBits = 24;
				glpfd.cStencilBits = 8;
				glpfd.iLayerType = PFD_MAIN_PLANE;
				glpixelformat = ChoosePixelFormat(hdc, &glpfd);
			}
			else {
				Vector<int> attr;
				attr << WGL_DRAW_TO_WINDOW_ARB << GL_TRUE
					 << WGL_SUPPORT_OPENGL_ARB << GL_TRUE
					 << WGL_DOUBLE_BUFFER_ARB << GL_TRUE
					 << WGL_PIXEL_TYPE_ARB << WGL_TYPE_RGBA_ARB
					 << WGL_ACCELERATION_ARB << WGL_FULL_ACCELERATION_ARB
					 << WGL_COLOR_BITS_ARB << 32
					 << WGL_ALPHA_BITS_ARB << 8
					 << WGL_DEPTH_BITS_ARB << depthbits
					 << WGL_STENCIL_BITS_ARB << stencilbits;
				
				if(msaasamples > 1 && WGLEW_ARB_multisample) {
					attr << WGL_SAMPLE_BUFFERS_ARB << GL_TRUE
						 << WGL_SAMPLES_ARB << msaasamples;
				}
				
				attr << 0;
			
				UINT numformats = 0;
				if(!wglChoosePixelFormatARB(hdc, attr, nullptr, 1, &glpixelformat, &numformats) || numformats == 0) {
					glpfd.nSize = sizeof(glpfd);
					glpfd.nVersion = 1;
					glpfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
					glpfd.iPixelType = PFD_TYPE_RGBA;
					glpfd.cColorBits = 32;
					glpfd.cAlphaBits = 8;
					glpfd.cDepthBits = depthbits;
					glpfd.cStencilBits = stencilbits;
					glpfd.iLayerType = PFD_MAIN_PLANE;
					glpixelformat = ChoosePixelFormat(hdc, &glpfd);
				}
			}
			
			DescribePixelFormat(hdc, glpixelformat, sizeof(PIXELFORMATDESCRIPTOR), &glpfd);
			if(!SetPixelFormat(hdc, glpixelformat, &glpfd))
				return;
			
			if(pass == 0) {
				HGLRC tmprc = wglCreateContext(hdc);
				wglMakeCurrent(hdc, tmprc);
			
				glewExperimental = GL_TRUE;
				glewInit();
				while(glGetError() != GL_NO_ERROR)
					;
				bool enhancedmode = glewIsSupported("GL_VERSION_2_1") != 0;
				if(enhancedmode) {
					wglewInit();                                 // Resolves wglChoosePixelFormatARB etc.
					enhancedmode = WGLEW_ARB_pixel_format != 0;  // Actual gate for pass 1, not GL version
				}
			
				wglMakeCurrent(nullptr, nullptr);
				wglDeleteContext(tmprc);
				ReleaseDC(hwnd, hdc);
				DestroyWindow(hwnd);
			
				if(!enhancedmode) {
					HWND fhw = CreateWindowA(wc.lpszClassName, "Fake Window",
					                         WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
					                         0, 0, 1, 1, nullptr, nullptr,
					                         wc.hInstance, nullptr);
					if(fhw) {
						HDC fdc = ::GetDC(fhw);
						if(fdc && SetPixelFormat(fdc, glpixelformat, &glpfd)) {
							glmasterhwnd = fhw;
							glmasterhdc = fdc;
							glmastercontext = CreateSharedGLContext(fdc, nullptr);
						}
					}
					break;
				}
			}
			else {
				glmasterhwnd = hwnd;
				glmasterhdc = hdc;
				glmastercontext = CreateSharedGLContext(hdc, nullptr);
			}
		}

		if(glmasterhdc && glmastercontext && wglMakeCurrent(glmasterhdc, glmastercontext)) {
			glewExperimental = GL_TRUE;
			glewInit();
			while(glGetError() != GL_NO_ERROR)
				;
			wglMakeCurrent(nullptr, nullptr);
		}
	}
}

void SculptorCtrl::CreateContext()
{
	MakeGLContext();
}

void SculptorCtrl::GLPane::Destroy()
{
	if(glcontext) {
		if(ctrl) {
			if(HWND hwnd = GetHWND()) {
				HDC hdc = GetDC(hwnd);
				if(hdc && wglMakeCurrent(hdc, glcontext)) {
					ctrl->glpipeline.DestroyContextGL((int64)(intptr_t) glcontext);
					wglMakeCurrent(nullptr, nullptr);
				}
				if(hdc)
					ReleaseDC(hwnd, hdc);
			}
		}
		wglDeleteContext(glcontext);
		glcontext = nullptr;
	}
}

void SculptorCtrl::GLPane::State(int reason)
{
	DHCtrl::State(reason);
	
	if(reason == OPEN) {
		HWND hwnd = GetHWND();
		SculptorCtrl::CreateContext();
		HDC hdc = GetDC(hwnd);
		if(SetPixelFormat(hdc, glpixelformat, &glpfd))
			glcontext = CreateSharedGLContext(hdc, glmastercontext);
		ReleaseDC(hwnd, hdc);
	}
	else
	if(reason == CLOSE)
		Destroy();
}

void SculptorCtrl::GLPane::ExecuteGL(HDC hdc, Event<> render, bool swapbuffers)
{
	if(!glcontext)
		return;

	wglMakeCurrent(hdc, glcontext);
	render();
	if(swapbuffers)
		SwapBuffers(hdc);
	else
		glFlush();
	wglMakeCurrent(nullptr, nullptr);
}

void SculptorCtrl::GLPane::ExecuteGL(Event<> render, bool swapbuffers)
{
	HWND hwnd = GetHWND();
	SculptorCtrl::CreateContext();
	HDC hdc = GetDC(hwnd);
	ExecuteGL(hdc, render, swapbuffers);
	ReleaseDC(hwnd, hdc);
}

LRESULT SculptorCtrl::GLPane::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	if(message == WM_PAINT && glcontext) {
		PAINTSTRUCT ps;
		HWND hwnd = GetHWND();
		BeginPaint(hwnd, &ps);
		ExecuteGL(ps.hdc, [&] { ctrl->DoRender(); }, ctrl->doublebuffering);
		EndPaint(hwnd, &ps);
		return 0;
	}
	
	return DHCtrl::WindowProc(message, wParam, lParam);
}

Image SculptorCtrl::GLPane::MouseEvent(int event, Point p, int zdelta, dword keyflags)
{
	p = p - GetScreenView().TopLeft() + ctrl->GetScreenView().TopLeft();
	return ctrl->MouseEvent(event, p, zdelta, keyflags);
}

void SculptorCtrl::GLPane::Pen(Point p, const PenInfo& pen, dword keyflags)
{
	(ctrl->mousetarget ? ctrl->mousetarget : ctrl)->Pen(p, pen, keyflags);
}

void SculptorCtrl::ExecuteGL(Event<> gl, bool swapbuffers)
{
	if(pane.GetHWND()) {
		pane.ExecuteGL(gl, swapbuffers);
		return;
	}

	CreateContext();
	if(!glmasterhdc || !glmastercontext)
		return;

	wglMakeCurrent(glmasterhdc, glmastercontext);
	gl();
	glFlush();
	wglMakeCurrent(nullptr, nullptr);
}

#endif

}